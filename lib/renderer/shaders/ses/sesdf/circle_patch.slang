import camera;
import draw_record;
import model;
import representation;
import ses.sesdf.common;
import transparency;

//#define SHOW_IMPOSTORS

static const uint  MAX_STEPS  = 100u;
static const float BASE_BOUND = 5e-3f;

StructuredBuffer<uint2> circlePatchAtoms;

struct VertexOutput
{
	float4					position : SV_Position;
	float3					viewImpostorPosition;
	nointerpolation float4	circle;
	nointerpolation float3	normal;
	nointerpolation float3	boxPosition;
	nointerpolation float3	boxDimension;
	nointerpolation float4	rotation;
	nointerpolation float4	boundingSphere;
	nointerpolation float	probeRadius;
	nointerpolation float3	color;
	nointerpolation uint	selected;
	nointerpolation float	opacity;
};

VertexOutput patchVertex(
	const uint p_vertexId,
	const uint p_firstVertex,
	const uint p_drawId,
	const bool p_transparentPass
)
{
	const uint		 vertex		 = p_firstVertex + p_vertexId;
	const DrawRecord draw		 = loadDrawRecord( p_drawId );
	const uint2		 atoms		 = circlePatchAtoms[ indices[ vertex / VERTICES_PER_PATCH ] ];
	const float4x4	 modelView	 = loadModel( draw.idModel ).matrixModelView;
	const float		 probeRadius = representations[ draw.data0 ].sesProbeRadius;

	const float4 atom1 = sesAtoms[ atoms.x ];
	const float4 atom2 = sesAtoms[ atoms.y ];
	const float4 first	= float4( mul( modelView, float4( atom1.xyz, 1.f ) ).xyz, atom1.w );
	const float4 second = float4( mul( modelView, float4( atom2.xyz, 1.f ) ).xyz, atom2.w );

	VertexOutput output;
	output.circle	   = computeCircle( first, second, probeRadius );
	output.normal	   = normalize( second.xyz - first.xyz );
	output.rotation	   = toLocalSpaceTransform( output.normal );
	output.probeRadius = probeRadius;
	output.color	   = ( sesAtomColor( atoms.x ) + sesAtomColor( atoms.y ) ) * 0.5f;
	output.selected	   = sesAtomSelection( atoms.x ) | sesAtomSelection( atoms.y );
	output.opacity 	   = representations[ draw.data0 ].sesOpacity;

	const float3 point		 = output.circle.xyz + orthogonalVector( output.normal ) * output.circle.w;
	const float4 smallCircle1 = computeSmallCircle( first, output.normal, point );
	const float4 smallCircle2 = computeSmallCircle( second, output.normal, point );

	const float3 bound	= float3( 1.f, 1.f, 0.f );
	const float	 radius = max( smallCircle1.w, smallCircle2.w );
	const float	 inner	= max( 0.f, output.circle.w - probeRadius );
	float3		 boxMin = min( -bound * radius, -bound * inner );
	float3		 boxMax = max( bound * radius, bound * inner );

	output.boxDimension = float3( abs( ( boxMax - boxMin ).xy * 0.5f ),
								  length( smallCircle1.xyz - smallCircle2.xyz ) * 0.5f );

	const float4 inverseRotation = float4( -output.rotation.xyz, output.rotation.w );
	boxMin						 = quatMult( inverseRotation, boxMin );
	boxMax						 = quatMult( inverseRotation, boxMax );
	output.boxPosition = ( smallCircle1.xyz + smallCircle2.xyz ) * 0.5f + ( boxMax + boxMin ) * 0.5f;

	output.boundingSphere = computeBoundingSphere( first, second, point );

	output.viewImpostorPosition = impostorPosition( output.boundingSphere.xyz, output.boundingSphere.w, vertex );
	output.position				= mul( camera.matrixProjection, float4( output.viewImpostorPosition, 1.f ) );
	if ( !isInPass( output.opacity, p_transparentPass ) )
	{
		output.position = CULLED_POSITION;
	}
	return output;
}

[shader( "vertex" )]
VertexOutput vertexMain(
	const uint p_vertexId : SV_VertexID,
	const uint p_firstVertex : SV_StartVertexLocation,
	const uint p_drawId : SV_StartInstanceLocation
)
{
	return patchVertex( p_vertexId, p_firstVertex, p_drawId, false );
}

[shader( "vertex" )]
VertexOutput vertexTransparent(
	const uint p_vertexId : SV_VertexID,
	const uint p_firstVertex : SV_StartVertexLocation,
	const uint p_drawId : SV_StartInstanceLocation
)
{
	return patchVertex( p_vertexId, p_firstVertex, p_drawId, true );
}

float sdTorus( const VertexOutput p_input, const float3 p_point, out float3 p_closestPoint )
{
	p_closestPoint = closestPointOnCircle( p_input.circle, p_input.normal, p_point );
	return p_input.probeRadius - distance( p_point, p_closestPoint );
}

bool sphereTracing(
	const VertexOutput p_input,
	const float3	   p_origin,
	const float3	   p_direction,
	const float		   p_far,
	out float3		   p_closestPoint,
	inout float		   p_t
)
{
	for ( uint i = 0u; i < MAX_STEPS && p_t < p_far; ++i )
	{
		const float d = abs( sdTorus( p_input, p_origin + p_direction * p_t, p_closestPoint ) );
		if ( d < BASE_BOUND )
		{
			return true;
		}

		p_t += max( d, BASE_BOUND );
	}

	return false;
}

bool intersectPatch( const VertexOutput p_input, out float3 p_hit, out float3 p_normal )
{
	const float3 origin	   = p_input.viewImpostorPosition;
	const float3 direction = rayDirection( origin );

	const float2 box = intersectOrientedBox(
		origin, direction, p_input.boxPosition, p_input.boxDimension, p_input.rotation
	);
	const float2 sphere = intersectSphere( origin, direction, p_input.boundingSphere );

	float  t			= max( box.x, max( sphere.x, 0.f ) );
	float3 closestPoint = origin;
	if ( box.x == -1.f || sphere.x == -1.f
		 || !sphereTracing( p_input, origin, direction, min( box.y, sphere.y ), closestPoint, t ) )
	{
		return false;
	}

	const float3 hit = origin + direction * t;
	const float3 normal = faceCamera( normalize( closestPoint - hit ), origin );

	p_hit	 = hit;
	p_normal = normal;
	return true;
}

[shader( "fragment" )]
FragmentOutput fragmentMain( const VertexOutput p_input )
{
	float3 hit;
	float3 normal;
	if ( !intersectPatch( p_input, hit, normal ) )
	{
#ifdef SHOW_IMPOSTORS
		return impostorOutput( p_input.viewImpostorPosition, p_input.selected );
#else
		discard;
#endif
	}

	return patchOutput( hit, normal, p_input.color, p_input.selected );
}

[shader( "fragment" )]
TransparentOutput fragmentTransparent( const VertexOutput p_input )
{
	float3 hit;
	float3 normal;
	if ( !intersectPatch( p_input, hit, normal ) || isBehindOpaque( hit, p_input.position.xy ) )
	{
		discard;
	}

	return transparentOutput( hit, normal, p_input.color, p_input.opacity, p_input.position.xy );
}

[shader( "fragment" )]
FrontOutput fragmentFront( const VertexOutput p_input )
{
	float3 hit;
	float3 normal;
	if ( !intersectPatch( p_input, hit, normal ) || isBehindOpaque( hit, p_input.position.xy ) )
	{
		discard;
	}

	return frontOutput( hit );
}
