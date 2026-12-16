import packed_data;
import shading.common;

struct DiffuseLighting : ILighting
{
	static float compute( const UnpackedData p_data, const float3 p_lightDirection )
	{ return max( dot( p_data.normal, p_lightDirection ), 0.f ); }
};

[shader( "vertex" )]
ShadingVertex vertexMain( const uint p_vertexId : SV_VertexID ) { return shadingVertex( p_vertexId ); }

[shader( "fragment" )]
float4 fragmentMain( const ShadingVertex p_input ) : SV_Target0 { return shade<DiffuseLighting>( p_input ); }
