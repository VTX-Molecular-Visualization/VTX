module glossy_lighting;

import packed_data;
import shading.config;
import shading.lighting;

public struct GlossyLighting : ILighting
{
	public static float compute( const UnpackedData p_data, const float3 p_lightDirection )
	{
		const float	 diffuse	   = 1.f - shading.specularFactor;
		const float3 viewDirection = normalize( -p_data.viewPosition );
		const float3 halfway	   = normalize( p_lightDirection + viewDirection );
		const float	 specular
			= shading.specularFactor * pow( max( dot( halfway, p_data.normal ), 0.f ), shading.shininess );
		const float cosTheta = max( dot( p_data.normal, p_lightDirection ), 0.f );
		return ( diffuse + specular ) * cosTheta;
	}
};
