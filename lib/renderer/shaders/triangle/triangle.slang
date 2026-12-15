import camera;
import draw_record;
import model;
import packed_data;
import vertex_attribute;

StructuredBuffer<float> positions;
StructuredBuffer<float> normals;

struct VertexOutput
{
	float4 position : SV_Position;
	float3 viewPosition;
	float3 normal;
};

struct FragmentOutput
{
	uint4  packedData : SV_Target0;
	float4 color : SV_Target1;
	uint2  id : SV_Target2;
};

[shader( "vertex" )]
VertexOutput vertexMain(
	const uint p_vertexId : SV_VertexID,
	const uint p_baseVertex : SV_StartVertexLocation,
	const uint p_drawId : SV_StartInstanceLocation
)
{
	const uint	vertex = p_baseVertex + p_vertexId;
	const Model model  = loadModel( loadDrawIndexedRecord( p_drawId ).idModel );

	VertexOutput output;
	output.viewPosition = mul( model.matrixModelView, float4( loadFloat3( positions, vertex ), 1.f ) ).xyz;
	output.normal		= normalize( mul( model.matrixNormal, float4( loadFloat3( normals, vertex ), 0.f ) ).xyz );
	output.position		= mul( camera.matrixProjection, float4( output.viewPosition, 1.f ) );
	return output;
}

[shader( "fragment" )]
FragmentOutput fragmentMain( const VertexOutput p_input )
{
	FragmentOutput output;
	output.packedData = packData( p_input.viewPosition, p_input.normal, 0u );
	output.color	  = float4( 0.8f, 0.8f, 0.8f, 1.f );
	output.id		  = uint2( 0u );
	return output;
}
