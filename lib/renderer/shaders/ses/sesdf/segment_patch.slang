import camera;
import draw_record;
import model;
import representation;
import ses.sesdf.common;
import transparency;

//#define SHOW_IMPOSTORS

static const uint  MAX_STEPS  = 100u;
static const float BASE_BOUND = 5e-3f;

StructuredBuffer<uint4>	 segmentPatchIds;
StructuredBuffer<float4> sesProbes;

struct VertexOutput
{
	float4					position : SV_Position;
	float3					viewImpostorPosition;
	nointerpolation float4	circle;
	nointerpolation float3	normal;
	nointerpolation float	maxAngle;
	nointerpolation float3	v1;
	nointerpolation float3	v2;
	nointerpolation float3	boxPosition;
	nointerpolation float3	boxDimension;
	nointerpolation float4	rotation;
	nointerpolation float4	boundingSphere;
	nointerpolation float	probeRadius;
	nointerpolation float3	color;
	nointerpolation uint	selected;
	nointerpolation float	opacity;
};

struct Bound
{
	float3 min;
	float3 max;
};

Bound getArcBoundingBox( const float3 p_v1, const float3 p_v2, const float3 p_normal, const float p_maxAngle )
{
	const float3 right = normalize( cross( p_v1, p_normal ) );

	Bound bound;
	bound.min = min( p_v1, p_v2 );
	bound.max = max( p_v1, p_v2 );
	for ( uint i = 0u; i < 3u; ++i )
	{
		const float angle = atan2( right[ i ], p_v1[ i ] );
		const float3 v	  = normalize( cos( angle ) * p_v1 + sin( angle ) * right );
		if ( angleBetweenEdges( p_v1, v, p_normal ) < p_maxAngle )
		{
			bound.max = max( bound.max, v );
		}
		if ( angleBetweenEdges( p_v1, -v, p_normal ) < p_maxAngle )
		{
			bound.min = min( bound.min, -v );
		}
	}
	return bound;
}

VertexOutput patchVertex(
	const uint p_vertexId,
	const uint p_firstVertex,
	const uint p_drawId,
	const bool p_transparentPass
)
{
	const uint		 vertex		 = p_firstVertex + p_vertexId;
	const DrawRecord draw		 = loadDrawRecord( p_drawId );
	const uint4		 ids		 = segmentPatchIds[ indices[ vertex / VERTICES_PER_PATCH ] ];
	const float4x4	 modelView	 = loadModel( draw.idModel ).matrixModelView;
	const float		 probeRadius = representations[ draw.data0 ].sesProbeRadius;

	const float4 atom1 = sesAtoms[ ids.x ];
	const float4 atom2 = sesAtoms[ ids.y ];
	const float4 start = float4( mul( modelView, float4( atom1.xyz, 1.f ) ).xyz, atom1.w );
	const float4 end   = float4( mul( modelView, float4( atom2.xyz, 1.f ) ).xyz, atom2.w );

	const float3 point1 = mul( modelView, float4( sesProbes[ ids.z ].xyz, 1.f ) ).xyz;
	const float3 point2 = mul( modelView, float4( sesProbes[ ids.w ].xyz, 1.f ) ).xyz;

	VertexOutput output;
	output.circle	   = computeCircle( start, end, probeRadius );
	output.v1		   = ( point1 - output.circle.xyz ) / output.circle.w;
	output.v2		   = ( point2 - output.circle.xyz ) / output.circle.w;
	output.normal	   = normalize( end.xyz - start.xyz );
	output.maxAngle	   = angleBetweenEdges( output.v1, output.v2, output.normal );
	output.rotation	   = toLocalSpaceTransform( output.normal );
	output.probeRadius = probeRadius;
	output.color	   = ( sesAtomColor( ids.x ) + sesAtomColor( ids.y ) ) * 0.5f;
	output.selected	   = sesAtomSelection( ids.x ) | sesAtomSelection( ids.y );
	output.opacity 	   = representations[ draw.data0 ].sesOpacity;

	const float4 smallCircle1 = computeSmallCircle( start, output.normal, point1 );
	const float4 smallCircle2 = computeSmallCircle( end, output.normal, point1 );

	const Bound bound  = getArcBoundingBox( quatMult( output.rotation, output.v1 ),
											quatMult( output.rotation, output.v2 ),
											float3( 0.f, 0.f, 1.f ),
											output.maxAngle );
	const float radius = max( smallCircle1.w, smallCircle2.w );
	const float inner  = max( 0.f, output.circle.w - probeRadius );
	float3		boxMin = min( bound.min * radius, bound.min * inner );
	float3		boxMax = max( bound.max * radius, bound.max * inner );

	output.boxDimension = float3( abs( ( boxMax - boxMin ).xy * 0.5f ),
								  length( smallCircle1.xyz - smallCircle2.xyz ) * 0.5f );

	const float4 inverseRotation = float4( -output.rotation.xyz, output.rotation.w );
	boxMin						 = quatMult( inverseRotation, boxMin );
	boxMax						 = quatMult( inverseRotation, boxMax );
	output.boxPosition = ( smallCircle1.xyz + smallCircle2.xyz ) * 0.5f + ( boxMax + boxMin ) * 0.5f;

	output.boundingSphere = computeBoundingSphere( start, end, point1 );

	const float3 corner			= smallCircle2.xyz + boxMax;
	const float3 impostorCenter = ( corner + smallCircle1.xyz + boxMin ) * 0.5f;
	const float	 impostorRadius = distance( impostorCenter, corner );

	output.viewImpostorPosition = impostorPosition( impostorCenter, impostorRadius, vertex );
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

float sdCircle( const float3 p_point, const float4 p_circle, const float3 p_normal )
{
	return length( closestPointOnCircle( p_circle, p_normal, p_point ) - p_point );
}

float sdTorusSegment(
	const VertexOutput p_input,
	const float3	   p_point,
	const float4	   p_circle1,
	const float3	   p_normal1,
	const float4	   p_circle2,
	const float3	   p_normal2,
	out float3		   p_closestPoint
)
{
	p_closestPoint = closestPointOnCircle( p_input.circle, p_input.normal, p_point );

	const float3 v = ( p_closestPoint - p_input.circle.xyz ) / p_input.circle.w;
	if ( angleBetweenEdges( p_input.v1, v, p_input.normal ) < p_input.maxAngle )
	{
		return p_input.probeRadius - distance( p_point, p_closestPoint );
	}

	if ( distance( p_point, p_circle1.xyz ) < distance( p_point, p_circle2.xyz ) )
	{
		return sdCircle( p_point, p_circle1, p_normal1 );
	}
	return sdCircle( p_point, p_circle2, p_normal2 );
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
	const float4 circle1 = float4( p_input.circle.xyz + p_input.v1 * p_input.circle.w, p_input.probeRadius );
	const float4 circle2 = float4( p_input.circle.xyz + p_input.v2 * p_input.circle.w, p_input.probeRadius );
	const float3 normal1 = cross( p_input.normal, p_input.v1 );
	const float3 normal2 = cross( p_input.normal, p_input.v2 );
	const float	 bound	 = max( length( p_origin ) * BASE_BOUND * 0.1f, BASE_BOUND );

	for ( uint i = 0u; i < MAX_STEPS && p_t < p_far; ++i )
	{
		const float3 point = p_origin + p_direction * p_t;
		const float	 d = abs( sdTorusSegment( p_input, point, circle1, normal1, circle2, normal2, p_closestPoint ) );
		if ( d < bound )
		{
			return true;
		}

		p_t += max( d, bound );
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

	const float3 hit	= origin + direction * t;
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
