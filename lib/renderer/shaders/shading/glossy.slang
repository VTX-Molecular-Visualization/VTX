import packed_data;
import shading.common;

struct GlossyLighting : ILighting
{
	static float compute( const UnpackedData p_data, const float3 p_lightDirection )
	{
		const float	 diffuse	   = 1.f - uniforms.specularFactor;
		const float3 viewDirection = normalize( -p_data.viewPosition );
		const float3 halfway	   = normalize( p_lightDirection + viewDirection );
		const float	 specular
			= uniforms.specularFactor * pow( max( dot( halfway, p_data.normal ), 0.f ), uniforms.shininess );
		const float cosTheta = max( dot( p_data.normal, p_lightDirection ), 0.f );
		return ( diffuse + specular ) * cosTheta;
	}
};

[shader( "vertex" )]
ShadingVertex vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION ) { return shadingVertex( inPosition ); }

[shader( "fragment" )]
float4 fragmentMain( const ShadingVertex p_input ) : SV_Target0 { return shade<GlossyLighting>( p_input ); }
