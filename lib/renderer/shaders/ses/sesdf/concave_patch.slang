import camera;
import draw_record;
import model;
import representation;
import ses.sesdf.common;
import transparency;

//#define SHOW_IMPOSTORS

StructuredBuffer<float4> sesProbes;
StructuredBuffer<int4>	 sesProbeAtomIndices;
StructuredBuffer<float4> sesProbeNeighbors;

struct VertexOutput
{
	float4					position : SV_Position;
	float3					viewImpostorPosition;
	nointerpolation float3	probe;
	nointerpolation float4	plane1;
	nointerpolation float4	plane2;
	nointerpolation float4	plane3;
	nointerpolation uint	firstNeighbor;
	nointerpolation uint	neighborCount;
	nointerpolation uint	model;
	nointerpolation float	probeRadius;
	nointerpolation float3	color;
	nointerpolation uint	selected;
	nointerpolation float	opacity;
};

float4 computePlane( const float3 p_point, float3 p_normal, const float3 p_direction )
{
	p_normal *= sign( dot( p_direction, p_normal ) );
	return float4( p_normal, dot( p_point, p_normal ) );
}

VertexOutput patchVertex(
	const uint p_vertexId,
	const uint p_firstVertex,
	const uint p_drawId,
	const bool p_transparentPass
)
{
	const uint			 vertex			= p_firstVertex + p_vertexId;
	const DrawRecord	 draw			= loadDrawRecord( p_drawId );
	const uint			 probe			= indices[ vertex / VERTICES_PER_PATCH ];
	const uint3			 atoms			= uint3( sesProbeAtomIndices[ probe ].xyz );
	const float4x4		 modelView		= loadModel( draw.idModel ).matrixModelView;
	const Representation representation = representations[ draw.data0 ];

	VertexOutput output;
	output.probe		 = mul( modelView, float4( sesProbes[ probe ].xyz, 1.f ) ).xyz;
	output.firstNeighbor = probe * representation.sesMaxProbeNeighborNb;
	output.neighborCount = uint( sesProbeAtomIndices[ probe ].w );
	output.model		 = draw.idModel;
	output.probeRadius	 = representation.sesProbeRadius;
	output.color = ( sesAtomColor( atoms.x ) + sesAtomColor( atoms.y ) + sesAtomColor( atoms.z ) ) / 3.f;
	output.selected = sesAtomSelection( atoms.x ) | sesAtomSelection( atoms.y ) | sesAtomSelection( atoms.z );
	output.opacity  = representation.sesOpacity;

	const float3 p1 = output.probe;
	const float3 p2 = mul( modelView, float4( sesAtoms[ atoms.x ].xyz, 1.f ) ).xyz;
	const float3 p3 = mul( modelView, float4( sesAtoms[ atoms.y ].xyz, 1.f ) ).xyz;
	const float3 p4 = mul( modelView, float4( sesAtoms[ atoms.z ].xyz, 1.f ) ).xyz;

	const float3 toCenter = normalize( ( p2 + p3 + p4 ) / 3.f - p1 );
	const float3 p2p1	  = normalize( p2 - p1 );
	const float3 p3p1	  = normalize( p3 - p1 );
	const float3 p4p1	  = normalize( p4 - p1 );

	output.plane1 = computePlane( p1, cross( p2p1, p3p1 ), toCenter );
	output.plane2 = computePlane( p1, cross( p2p1, p4p1 ), toCenter );
	output.plane3 = computePlane( p1, cross( p3p1, p4p1 ), toCenter );

	output.viewImpostorPosition = impostorPosition( output.probe, output.probeRadius, vertex );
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

bool isInFrustum( const VertexOutput p_input, const float3 p_point )
{
	return dot( p_point, p_input.plane1.xyz ) - p_input.plane1.w > 1e-4f
		   && dot( p_point, p_input.plane2.xyz ) - p_input.plane2.w > 1e-4f
		   && dot( p_point, p_input.plane3.xyz ) - p_input.plane3.w > 1e-4f;
}

bool isOutsideNeighbors( const VertexOutput p_input, const float3 p_point )
{
	const float3 point = mul( loadModel( p_input.model ).matrixModelViewInv, float4( p_point, 1.f ) ).xyz;
	for ( uint i = p_input.firstNeighbor; i < p_input.firstNeighbor + p_input.neighborCount; ++i )
	{
		if ( distance( point, sesProbeNeighbors[ i ].xyz ) - p_input.probeRadius <= -1e-3f )
		{
			return false;
		}
	}

	return true;
}

bool isInPatch( const VertexOutput p_input, const float3 p_point )
{
	return isInFrustum( p_input, p_point ) && isOutsideNeighbors( p_input, p_point );
}

bool intersectPatch( const VertexOutput p_input, out float3 p_hit, out float3 p_normal )
{
	const float3 origin	   = p_input.viewImpostorPosition;
	const float3 direction = rayDirection( origin );

	const float2 distances = intersectSphere( origin, direction, float4( p_input.probe, p_input.probeRadius ) );

	float  t   = -1.f;
	float3 hit = origin;
	if ( distances.x != -1.f || distances.y != -1.f )
	{
		float3 point = origin + direction * distances.y;
		if ( isInPatch( p_input, point ) )
		{
			hit = point;
			t	= distances.y;
		}

		point = origin + direction * distances.x;
		if ( ( t < 0.f || distances.x <= t ) && isInPatch( p_input, point ) )
		{
			hit = point;
			t	= distances.x;
		}
	}

	if ( t < 0.f )
	{
		return false;
	}

	float3 normal = normalize( hit - p_input.probe );
	normal *= -sign( dot( normal, direction ) );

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
