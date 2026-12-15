import packed_data;
import shading.common;

struct FlatLighting : ILighting
{
	static float compute( const UnpackedData p_data, const float3 p_lightDirection ) { return 1.f; }
};

[shader( "vertex" )]
ShadingVertex vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION ) { return shadingVertex( inPosition ); }

[shader( "fragment" )]
float4 fragmentMain( const ShadingVertex p_input ) : SV_Target0 { return shade<FlatLighting>( p_input ); }
