import camera;
import packed_data;
import shading.common;

static const float PI					  = 3.14159265359f;
static const float TRIPLANAR_SHARPNESS	  = 4.f;
static const float TRIPLANAR_SCALE_FACTOR = 0.1f;

static const uint MATERIAL_TEXTURE_ALBEDO			 = 1u << 0u;
static const uint MATERIAL_TEXTURE_NORMAL			 = 1u << 1u;
static const uint MATERIAL_TEXTURE_METALLIC			 = 1u << 2u;
static const uint MATERIAL_TEXTURE_ROUGHNESS		 = 1u << 3u;
static const uint MATERIAL_TEXTURE_AMBIENT_OCCLUSION = 1u << 4u;
static const uint MATERIAL_TEXTURE_EMISSIVE			 = 1u << 5u;

// Triplanar UV.
struct TriplanarData
{
	float2 uvX;
	float2 uvY;
	float2 uvZ;
	float3 weights;
	float3 normalWeights;
	float3 signs;
};

// Sampled material properties.
struct SampledMaterial
{
	float3 albedo;
	float3 normal;
	float  metallic;
	float  roughness;
	float  ambientOcclusion;
	float3 emissive;
};

[shader( "vertex" )]
ShadingVertex vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION ) { return shadingVertex( inPosition ); }

bool hasMaterialTexture( const uint p_texture ) { return ( uniforms.materialTextureMask & p_texture ) != 0u; }

// Triplanar projection for texture UV mapping.
TriplanarData buildTriplanarData( const float3 p_worldPosition, const float3 p_worldNormal )
{
	const float	  scale = uniforms.materialTextureScale * TRIPLANAR_SCALE_FACTOR;
	TriplanarData data;
	data.signs	 = step( float3( 0.f ), p_worldNormal ) * 2.f - 1.f;
	data.uvX	 = float2( -data.signs.x * p_worldPosition.z, p_worldPosition.y ) * scale;
	data.uvY	 = float2( -data.signs.y * p_worldPosition.x, p_worldPosition.z ) * scale;
	data.uvZ	 = float2( data.signs.z * p_worldPosition.x, p_worldPosition.y ) * scale;
	data.weights = pow( abs( p_worldNormal ), float3( TRIPLANAR_SHARPNESS ) );
	data.weights /= max( data.weights.x + data.weights.y + data.weights.z, 0.0001f );
	data.normalWeights = abs( p_worldNormal );
	data.normalWeights /= max( data.normalWeights.x + data.normalWeights.y + data.normalWeights.z, 0.0001f );

	return data;
}

// Sample a texture using triplanar data.
float4 sampleTriplanar( Sampler2D p_texture, const TriplanarData p_data )
{
	return p_texture.Sample( p_data.uvX ) * p_data.weights.x + p_texture.Sample( p_data.uvY ) * p_data.weights.y
		   + p_texture.Sample( p_data.uvZ ) * p_data.weights.z;
}

// Sample normal texture.
float3 sampleTriplanarNormal( Sampler2D p_texture, const TriplanarData p_data )
{
	const float3 normalX	  = p_texture.Sample( p_data.uvX ).xyz * 2.f - 1.f;
	const float3 normalY	  = p_texture.Sample( p_data.uvY ).xyz * 2.f - 1.f;
	const float3 normalZ	  = p_texture.Sample( p_data.uvZ ).xyz * 2.f - 1.f;
	const float3 worldNormalX = float3( p_data.signs.x * normalX.z, normalX.y, -p_data.signs.x * normalX.x );
	const float3 worldNormalY = float3( -p_data.signs.y * normalY.x, p_data.signs.y * normalY.z, normalY.y );
	const float3 worldNormalZ = float3( p_data.signs.z * normalZ.x, normalZ.y, p_data.signs.z * normalZ.z );

	return normalize(
		worldNormalX * p_data.normalWeights.x + worldNormalY * p_data.normalWeights.y
		+ worldNormalZ * p_data.normalWeights.z
	);
}

// Sample material properties from textures and uniforms.
SampledMaterial sampleMaterial( const UnpackedData p_data, const float3 p_baseAlbedo )
{
	SampledMaterial material;
	material.albedo			  = p_baseAlbedo;
	material.normal			  = normalize( p_data.normal );
	material.metallic		  = clamp( uniforms.materialMetallic, 0.f, 1.f );
	material.roughness		  = clamp( uniforms.materialRoughness, 0.04f, 1.f );
	material.ambientOcclusion = 1.f;
	material.emissive		  = float3( 0.f );

	if ( uniforms.materialTextureMask == 0u )
	{
		material.emissive = material.albedo * uniforms.materialEmissive.a;
		return material;
	}

	const float3		worldPosition = mul( camera.matrixViewInv, float4( p_data.viewPosition, 1.f ) ).xyz;
	const float3		worldNormal	  = normalize( mul( float3x3( camera.matrixViewInv ), p_data.normal ) );
	const TriplanarData triplanar	  = buildTriplanarData( worldPosition, worldNormal );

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

	material.emissive = material.albedo * uniforms.materialEmissive.a;
	if ( hasMaterialTexture( MATERIAL_TEXTURE_EMISSIVE ) )
	{
		material.emissive = sampleTriplanar( materialEmissive, triplanar ).rgb * uniforms.materialEmissive.a;
	}

	// Clamp.
	material.metallic		  = clamp( material.metallic, 0.f, 1.f );
	material.roughness		  = clamp( material.roughness, 0.04f, 1.f );
	material.ambientOcclusion = clamp( material.ambientOcclusion, 0.f, 1.f );

	return material;
}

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
float3 computePBR( const float3 p_viewPosition, const float3 p_lightDirection, const SampledMaterial p_material )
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

	return ( diffuseWeight * p_material.albedo / PI + specular ) * nDotL;
}

// Compute environment lighting using IBL.
float3 computeEnvironmentLighting( const float3 p_viewPosition, const SampledMaterial p_material )
{
	// Use ambient if no env map.
	if ( uniforms.environmentEnabled == 0u )
	{
		return p_material.albedo * uniforms.ambientIntensity;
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

	return environmentColor * uniforms.iblIntensity * fresnel;
}

[shader( "fragment" )]
float4 fragmentMain( const ShadingVertex p_input ) : SV_Target0
{
	const int2 texCoord = int2( p_input.position.xy );

	const UnpackedData data = unpackData( packedData, texCoord );

	// Return if background.
	float4 background;
	if ( shadeBackground( data, p_input.worldDirection, background ) )
	{
		return background;
	}

	// Use camera as light.
	const float3 lightDirection
		= camera.isPerspective == 1 ? normalize( -data.viewPosition ) : float3( 0.f, 0.f, 1.f );

	// Albedo from previous pass.
	const float3 baseAlbedo = color.Load( int3( texCoord, 0 ) ).rgb;

	// Sample material.
	const SampledMaterial material = sampleMaterial( data, baseAlbedo );

	// Sample AO and apply texture AO.
	const float ao = sampleAmbientOcclusion( texCoord, data.viewPosition.z ) * material.ambientOcclusion;

	// Light.
	const float3 lightRadiance = uniforms.colorLight.rgb * uniforms.lightIntensity;

	// Compute direct lighting.
	const float3 directLighting = computePBR( data.viewPosition, lightDirection, material ) * lightRadiance;

	// Compute env lighting.
	const float3 environmentLighting = computeEnvironmentLighting( data.viewPosition, material );

	// Fog.
	const float fogFactor = computeFogFactor( -data.viewPosition.z );

	// Indirect lighting.
	const float3 indirectLighting = environmentLighting * ao;

	// Combine direct and indirect lighting with emissive.
	float3 sceneColor = directLighting + indirectLighting + material.emissive;

	// Apply fog.
	sceneColor = lerp( sceneColor, uniforms.colorFog.rgb, fogFactor );

	return float4( sceneColor, 1.0f );
}
