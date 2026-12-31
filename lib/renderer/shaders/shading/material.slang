module material;

import camera;
import packed_data;
import shading.config;

static const float TRIPLANAR_SHARPNESS	  = 4.f;
static const float TRIPLANAR_SCALE_FACTOR = 0.1f;
static const float MIN_FOOTPRINT_COSINE	  = 0.1f;

static const uint MATERIAL_TEXTURE_ALBEDO			 = 1u << 0u;
static const uint MATERIAL_TEXTURE_NORMAL			 = 1u << 1u;
static const uint MATERIAL_TEXTURE_METALLIC			 = 1u << 2u;
static const uint MATERIAL_TEXTURE_ROUGHNESS		 = 1u << 3u;
static const uint MATERIAL_TEXTURE_AMBIENT_OCCLUSION = 1u << 4u;
static const uint MATERIAL_TEXTURE_EMISSIVE			 = 1u << 5u;

public Sampler2D materialAlbedo;
public Sampler2D materialNormal;
public Sampler2D materialMetallic;
public Sampler2D materialRoughness;
public Sampler2D materialAmbientOcclusion;
public Sampler2D materialEmissive;

// Triplanar UV.
struct TriplanarData
{
	float2 uvX;
	float2 uvY;
	float2 uvZ;
	float3 weights;
	float3 normalWeights;
	float3 signs;
	float  gradient;
};

// Sampled material properties.
public struct SampledMaterial
{
	public float3 albedo;
	public float3 normal;
	public float  metallic;
	public float  roughness;
	public float  ambientOcclusion;
	public float3 emissive;
};

bool hasMaterialTexture( const uint p_texture ) { return ( shading.materialTextureMask & p_texture ) != 0u; }

float pixelFootprint( const UnpackedData p_data )
{
	const float	 viewDepth = camera.isPerspective == 1u ? -p_data.viewPosition.z : 1.f;
	const float	 footprint = 2.f * viewDepth / ( camera.matrixProjection[ 1 ][ 1 ] * float( camera.resolution.y ) );
	const float3 toCamera  = camera.isPerspective == 1u ? normalize( -p_data.viewPosition ) : float3( 0.f, 0.f, 1.f );

	return footprint / max( dot( normalize( p_data.normal ), toCamera ), MIN_FOOTPRINT_COSINE );
}

// Triplanar projection for texture UV mapping.
TriplanarData buildTriplanarData( const float3 p_worldPosition, const float3 p_worldNormal, const float p_footprint )
{
	const float	  scale = shading.materialTextureScale * TRIPLANAR_SCALE_FACTOR;
	TriplanarData data;
	data.gradient = p_footprint * scale;
	data.signs	  = step( float3( 0.f ), p_worldNormal ) * 2.f - 1.f;
	data.uvX	  = float2( -data.signs.x * p_worldPosition.z, p_worldPosition.y ) * scale;
	data.uvY	  = float2( -data.signs.y * p_worldPosition.x, p_worldPosition.z ) * scale;
	data.uvZ	  = float2( data.signs.z * p_worldPosition.x, p_worldPosition.y ) * scale;
	data.weights  = pow( abs( p_worldNormal ), float3( TRIPLANAR_SHARPNESS ) );
	data.weights /= max( data.weights.x + data.weights.y + data.weights.z, 0.0001f );
	data.normalWeights = abs( p_worldNormal );
	data.normalWeights /= max( data.normalWeights.x + data.normalWeights.y + data.normalWeights.z, 0.0001f );

	return data;
}

float4 sampleGradient( Sampler2D p_texture, const float2 p_uv, const float p_gradient )
{
	return p_texture.SampleGrad( p_uv, float2( p_gradient, 0.f ), float2( 0.f, p_gradient ) );
}

// Sample a texture using triplanar data.
float4 sampleTriplanar( Sampler2D p_texture, const TriplanarData p_data )
{
	return sampleGradient( p_texture, p_data.uvX, p_data.gradient ) * p_data.weights.x
		   + sampleGradient( p_texture, p_data.uvY, p_data.gradient ) * p_data.weights.y
		   + sampleGradient( p_texture, p_data.uvZ, p_data.gradient ) * p_data.weights.z;
}

// Sample normal texture.
float3 sampleTriplanarNormal( Sampler2D p_texture, const TriplanarData p_data )
{
	const float3 normalX	  = sampleGradient( p_texture, p_data.uvX, p_data.gradient ).xyz * 2.f - 1.f;
	const float3 normalY	  = sampleGradient( p_texture, p_data.uvY, p_data.gradient ).xyz * 2.f - 1.f;
	const float3 normalZ	  = sampleGradient( p_texture, p_data.uvZ, p_data.gradient ).xyz * 2.f - 1.f;
	const float3 worldNormalX = float3( p_data.signs.x * normalX.z, normalX.y, -p_data.signs.x * normalX.x );
	const float3 worldNormalY = float3( -p_data.signs.y * normalY.x, p_data.signs.y * normalY.z, normalY.y );
	const float3 worldNormalZ = float3( p_data.signs.z * normalZ.x, normalZ.y, p_data.signs.z * normalZ.z );

	return normalize(
		worldNormalX * p_data.normalWeights.x + worldNormalY * p_data.normalWeights.y
		+ worldNormalZ * p_data.normalWeights.z
	);
}

// Sample material properties from textures and uniforms.
public SampledMaterial sampleMaterial( const UnpackedData p_data, const float3 p_baseAlbedo )
{
	SampledMaterial material;
	material.albedo			  = p_baseAlbedo;
	material.normal			  = normalize( p_data.normal );
	material.metallic		  = clamp( shading.materialMetallic, 0.f, 1.f );
	material.roughness		  = clamp( shading.materialRoughness, 0.04f, 1.f );
	material.ambientOcclusion = 1.f;
	material.emissive		  = float3( 0.f );

	if ( shading.materialTextureMask == 0u )
	{
		material.emissive = material.albedo * shading.materialEmissive.a;
		return material;
	}

	const float3		worldPosition = mul( camera.matrixViewInv, float4( p_data.viewPosition, 1.f ) ).xyz;
	const float3		worldNormal	  = normalize( mul( float3x3( camera.matrixViewInv ), p_data.normal ) );
	const TriplanarData triplanar	  = buildTriplanarData( worldPosition, worldNormal, pixelFootprint( p_data ) );

	if ( hasMaterialTexture( MATERIAL_TEXTURE_ALBEDO ) )
	{
		material.albedo *= sampleTriplanar( materialAlbedo, triplanar ).rgb;
	}
	if ( hasMaterialTexture( MATERIAL_TEXTURE_NORMAL ) )
	{
		material.normal
			= normalize( mul( float3x3( camera.matrixView ), sampleTriplanarNormal( materialNormal, triplanar ) ) );
	}
	if ( hasMaterialTexture( MATERIAL_TEXTURE_METALLIC ) )
	{
		material.metallic *= sampleTriplanar( materialMetallic, triplanar ).r;
	}
	if ( hasMaterialTexture( MATERIAL_TEXTURE_ROUGHNESS ) )
	{
		material.roughness *= sampleTriplanar( materialRoughness, triplanar ).r;
	}
	if ( hasMaterialTexture( MATERIAL_TEXTURE_AMBIENT_OCCLUSION ) )
	{
		material.ambientOcclusion = sampleTriplanar( materialAmbientOcclusion, triplanar ).r;
	}

	material.emissive = material.albedo * shading.materialEmissive.a;
	if ( hasMaterialTexture( MATERIAL_TEXTURE_EMISSIVE ) )
	{
		material.emissive = sampleTriplanar( materialEmissive, triplanar ).rgb * shading.materialEmissive.a;
	}

	// Clamp.
	material.metallic		  = clamp( material.metallic, 0.f, 1.f );
	material.roughness		  = clamp( material.roughness, 0.04f, 1.f );
	material.ambientOcclusion = clamp( material.ambientOcclusion, 0.f, 1.f );

	return material;
}
