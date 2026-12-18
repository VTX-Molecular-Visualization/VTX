import camera;
import packed_data;
import vertex_attribute;

static const uint VERTICES_PER_VOXEL				   = 24u;
static const uint EDGE_CORNERS[ VERTICES_PER_VOXEL ] = { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 0u, 2u, 1u, 3u,
														 4u, 6u, 5u, 7u, 0u, 4u, 1u, 5u, 2u, 6u, 3u, 7u };

StructuredBuffer<float> voxelMins;
StructuredBuffer<float> voxelMaxs;

struct VertexOutput
{
	float4 position : SV_Position;
	float3 viewPosition;
};

struct FragmentOutput
{
	uint4  packedData : SV_Target0;
	float4 color : SV_Target1;
	uint2  id : SV_Target2;
};

[shader( "vertex" )]
VertexOutput vertexMain( const uint p_vertexId : SV_VertexID )
{
	const uint	 voxel	= p_vertexId / VERTICES_PER_VOXEL;
	const uint	 corner = EDGE_CORNERS[ p_vertexId % VERTICES_PER_VOXEL ];
	// Compute weight for each axis based on the EDGE_CORNERS binary value: 0 or 1 for each axis.
	const float3 weight = float3( corner & 1u, ( corner >> 1u ) & 1u, ( corner >> 2u ) & 1u );
	const float3 world	= lerp( loadFloat3( voxelMins, voxel ), loadFloat3( voxelMaxs, voxel ), weight );

	VertexOutput output;
	output.viewPosition = mul( camera.matrixView, float4( world, 1.f ) ).xyz;
	output.position		= mul( camera.matrixProjection, float4( output.viewPosition, 1.f ) );
	return output;
}

[shader( "fragment" )]
FragmentOutput fragmentMain( const VertexOutput p_input )
{
	const float3 normal = camera.isPerspective != 0u ? -normalize( p_input.viewPosition ) : float3( 0.f, 0.f, 1.f );

	FragmentOutput output;
	output.packedData = packData( p_input.viewPosition, normal, 0u );
	output.color	  = float4( 1.f );
	output.id		  = uint2( 0u );
	return output;
}
