module lighting;

import packed_data;
import shading.config;

static const uint LIGHTING_MODE_DIFFUSE = 0u;
static const uint LIGHTING_MODE_GLOSSY	= 1u;
static const uint LIGHTING_MODE_TOON	= 2u;
static const uint LIGHTING_MODE_FLAT	= 3u;

public interface ILighting
{
	static float compute( const UnpackedData p_data, const float3 p_lightDirection );
};

public struct DiffuseLighting : ILighting
{
	public static float compute( const UnpackedData p_data, const float3 p_lightDirection )
	{ return max( dot( p_data.normal, p_lightDirection ), 0.f ); }
};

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

public struct ToonLighting : ILighting
{
	public static float compute( const UnpackedData p_data, const float3 p_lightDirection )
	{
		const float intensity = dot( p_data.normal, p_lightDirection );
		float		lighting  = 1.f;

		for ( uint i = 0; i < shading.toonSteps; ++i )
		{
			const float range = float( i + 1 ) / float( shading.toonSteps );
			if ( intensity < range )
			{
				lighting = range;
				break;
			}
		}
		return lighting;
	}
};

public struct FlatLighting : ILighting
{
	public static float compute( const UnpackedData p_data, const float3 p_lightDirection ) { return 1.f; }
};

public float computeLighting( const UnpackedData p_data, const float3 p_lightDirection )
{
	switch ( shading.lightingMode )
	{
	case LIGHTING_MODE_GLOSSY: return GlossyLighting.compute( p_data, p_lightDirection );
	case LIGHTING_MODE_TOON: return ToonLighting.compute( p_data, p_lightDirection );
	case LIGHTING_MODE_FLAT: return FlatLighting.compute( p_data, p_lightDirection );
	default: return DiffuseLighting.compute( p_data, p_lightDirection );
	}
}
