module pbr_lighting;

import camera;
import constant;
import packed_data;
import shading.config;
import shading.environment;
import shading.material;

public struct PBRLighting
{
	public float3 base;
	public float3 reflection;
	public float  metallic;
};

// Distribution function based on GGX.
float distributionGGX( const float3 p_normal, const float3 p_halfway, const float p_roughness )
{
	const float alpha		 = p_roughness * p_roughness;
	const float alphaSquared = alpha * alpha;
	const float nDotH		 = max( dot( p_normal, p_halfway ), 0.f );
	const float nDotHSquared = nDotH * nDotH;
	const float denominator	 = nDotHSquared * ( alphaSquared - 1.f ) + 1.f;

	return alphaSquared / max( PI * denominator * denominator, 0.0001f );
}

// Geometry function based on Schlick-GGX approximation.
float geometrySchlickGGX( const float p_nDotDirection, const float p_roughness )
{
	const float roughness = p_roughness + 1.f;
	const float k		  = roughness * roughness / 8.f;

	return p_nDotDirection / max( p_nDotDirection * ( 1.f - k ) + k, 0.0001f );
}

// Geometry function based on Smith's method.
float geometrySmith( const float p_nDotV, const float p_nDotL, const float p_roughness )
{
	return geometrySchlickGGX( p_nDotV, p_roughness ) * geometrySchlickGGX( p_nDotL, p_roughness );
}

// Fresnel function based on Schlick's approximation.
float3 fresnelSchlick( const float p_cosTheta, const float3 p_f0 )
{
	return p_f0 + ( float3( 1.f ) - p_f0 ) * pow( clamp( 1.f - p_cosTheta, 0.f, 1.f ), 5.f );
}

// Compute PBR lighting using the Cook-Torrance model.
PBRLighting computeDirectLighting(
	const float3		  p_viewPosition,
	const float3		  p_lightDirection,
	const SampledMaterial p_material
)
{
	const float3 normal		   = normalize( p_material.normal );
	const float3 viewDirection = normalize( -p_viewPosition );
	const float3 halfway	   = normalize( viewDirection + p_lightDirection );

	const float roughness = p_material.roughness;
	const float metallic  = p_material.metallic;

	const float3 f0		 = lerp( float3( 0.04f ), p_material.albedo, metallic );
	const float3 fresnel = fresnelSchlick( max( dot( halfway, viewDirection ), 0.f ), f0 );

	const float nDotV = max( dot( normal, viewDirection ), 0.f );
	const float nDotL = max( dot( normal, p_lightDirection ), 0.f );

	const float geometry	 = geometrySmith( nDotV, nDotL, roughness );
	const float distribution = distributionGGX( normal, halfway, roughness );

	const float3 specular	   = distribution * geometry * fresnel / max( 4.f * nDotV * nDotL, 0.0001f );
	const float3 diffuseWeight = ( float3( 1.f ) - fresnel ) * ( 1.f - metallic );
	const float3 radiance	   = shading.colorLight.rgb * shading.lightIntensity * nDotL;

	PBRLighting lighting;
	lighting.base		= diffuseWeight * p_material.albedo / PI * radiance;
	lighting.reflection = specular * radiance;
	lighting.metallic	= metallic;
	return lighting;
}

// Compute environment lighting using IBL.
PBRLighting computeEnvironmentLighting( const float3 p_viewPosition, const SampledMaterial p_material )
{
	PBRLighting lighting;
	lighting.base		= float3( 0.f );
	lighting.reflection = float3( 0.f );
	lighting.metallic	= p_material.metallic;

	// Use ambient if no env map.
	if ( shading.environmentEnabled == 0u )
	{
		lighting.base = p_material.albedo * shading.ambientIntensity;
		return lighting;
	}

	// Approximated IBL, using the reflection vector to sample the environment map.
	const float3 normal				 = normalize( p_material.normal );
	const float3 viewDirection		 = normalize( -p_viewPosition );
	const float3 reflectionDirection = rotateEnvironmentDirection(
		normalize( mul( float3x3( camera.matrixViewInv ), reflect( -viewDirection, normal ) ) )
	);
	const float	 roughness = p_material.roughness;
	const float	 metallic  = p_material.metallic;
	const float3 f0		   = lerp( float3( 0.04f ), p_material.albedo, metallic );
	const float3 fresnel   = fresnelSchlick( max( dot( normal, viewDirection ), 0.f ), f0 );

	uint width, height, levels;
	environment.GetDimensions( 0, width, height, levels );
	const float	 maxMipLevel	  = float( max( int( levels ) - 1, 0 ) );
	const float3 environmentColor = environment.SampleLevel( reflectionDirection, roughness * maxMipLevel ).rgb;

	lighting.reflection = environmentColor * shading.iblIntensity * fresnel;
	return lighting;
}

public PBRLighting computePBRLighting(
	const UnpackedData p_data,
	const float3	   p_baseAlbedo,
	const float3	   p_lightDirection,
	const float		   p_ambientOcclusion
)
{
	const SampledMaterial material = sampleMaterial( p_data, p_baseAlbedo );
	const float			  ao		 = p_ambientOcclusion * material.ambientOcclusion;
	const PBRLighting	  direct	 = computeDirectLighting( p_data.viewPosition, p_lightDirection, material );
	const PBRLighting	  indirect = computeEnvironmentLighting( p_data.viewPosition, material );

	PBRLighting lighting;
	lighting.base		= direct.base + indirect.base * ao + material.emissive;
	lighting.reflection = direct.reflection + indirect.reflection * ao;
	lighting.metallic	= material.metallic;
	return lighting;
}
