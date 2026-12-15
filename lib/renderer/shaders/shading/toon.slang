import packed_data;
import shading.common;

struct ToonLighting : ILighting
{
	static float compute( const UnpackedData p_data, const float3 p_lightDirection )
	{
		const float intensity = dot( p_data.normal, p_lightDirection );
		float		lighting  = 1.f;

		for ( uint i = 0; i < uniforms.toonSteps; ++i )
		{
			const float range = float( i + 1 ) / float( uniforms.toonSteps );
			if ( intensity < range )
			{
				lighting = range;
				break;
			}
		}
		return lighting;
	}
};

[shader( "vertex" )]
ShadingVertex vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION ) { return shadingVertex( inPosition ); }

[shader( "fragment" )]
float4 fragmentMain( const ShadingVertex p_input ) : SV_Target0 { return shade<ToonLighting>( p_input ); }
