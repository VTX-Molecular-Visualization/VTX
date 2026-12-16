module common;

import camera;
import fullscreen;
import packed_data;
import texture_size;

// In.
public Sampler2D<uint4> packedData;
public Sampler2D		color;
public Sampler2D		ambientOcclusion;
public Sampler2D		depth;
public SamplerCube		environment;
public Sampler2D		materialAlbedo;
public Sampler2D		materialNormal;
public Sampler2D		materialMetallic;
public Sampler2D		materialRoughness;
public Sampler2D		materialAmbientOcclusion;
public Sampler2D		materialEmissive;

public struct Uniforms
{
	public float4 colorBackground;
	public float4 colorLight;
	public float4 colorFog;
	public float  specularFactor;
	public float  shininess;
	public uint	  toonSteps;
	public float  fogNear;
	public float  fogFar;
	public float  fogDensity;
	public float  ssaoScale;
	public uint	  environmentEnabled;
	public float  skyboxIntensity;
	public float  iblIntensity;
	public float  environmentRotation;
	public float  lightIntensity;
	public float  ambientIntensity;
	public uint	  materialTextureMask;
	public float4 materialEmissive;
	public float  materialMetallic;
	public float  materialRoughness;
	public float  materialOpacity;
	public float  materialTextureScale;
};

public ConstantBuffer<Uniforms> uniforms;

public struct ShadingVertex
{
	public float4 position		 : SV_Position;
	public float3 worldDirection : WORLD_DIRECTION;
};

public interface ILighting
{
	static float compute( const UnpackedData p_data, const float3 p_lightDirection );
};

public ShadingVertex shadingVertex( const uint p_vertexId )
{
	ShadingVertex output;
	output.position = fullscreenPosition( p_vertexId );

	const float	 aspect		   = float( camera.resolution.x ) / float( camera.resolution.y );
	const float3 viewDirection = float3(
		output.position.x * aspect * camera.tanHalfFov, output.position.y * camera.tanHalfFov, -1.f
	);
	output.worldDirection = mul( float3x3( camera.matrixViewInv ), viewDirection );
	return output;
}

// Joint bilateral upsampling guided by depth.
public float sampleAmbientOcclusion( const int2 p_texCoord, const float p_viewDepth )
{
	const int2 aoTextureSize = textureSize( ambientOcclusion );
	// No reconstruction is needed when AO and shading have the same resolution.
	if ( uniforms.ssaoScale <= 1.f )
	{
		return ambientOcclusion.Load( int3( clamp( p_texCoord, int2( 0 ), aoTextureSize - 1 ), 0 ) ).x;
	}

	// Locate the full-resolution pixel within the four surrounding low-resolution AO texels.
	const float2 aoPosition		  = ( float2( p_texCoord ) + 0.5f ) / uniforms.ssaoScale - 0.5f;
	const int2	 aoBase			  = int2( floor( aoPosition ) );
	const float2 fraction		  = frac( aoPosition );
	const int2	 depthTextureSize = textureSize( depth );
	const float	 sharpness		  = max( 1.f, 64.f / max( -p_viewDepth, 0.0001f ) );

	float weightedAO  = 0.f;
	float totalWeight = 0.f;
	for ( int y = 0; y < 2; ++y )
	{
		for ( int x = 0; x < 2; ++x )
		{
			const int2 offset  = int2( x, y );
			const int2 aoCoord = clamp( aoBase + offset, int2( 0 ), aoTextureSize - 1 );
			// Preserve bilinear interpolation away from depth discontinuities.
			const float2 axisWeight	   = lerp( float2( 1.f ) - fraction, fraction, float2( offset ) );
			const float	 spatialWeight = axisWeight.x * axisWeight.y;

			// Match the representative full-resolution depth used to compute this AO texel.
			const int2 depthCoord
				= clamp( int2( ( float2( aoCoord ) + 0.5f ) * uniforms.ssaoScale ), int2( 0 ), depthTextureSize - 1 );
			const float sampleViewDepth = -depth.Load( int3( depthCoord, 0 ) ).x;
			// Reject AO from another surface while smoothly blending nearby depths.
			const float depthWeight = exp2( -abs( sampleViewDepth - p_viewDepth ) * sharpness );
			const float weight		= spatialWeight * depthWeight;
			weightedAO += ambientOcclusion.Load( int3( aoCoord, 0 ) ).x * weight;
			totalWeight += weight;
		}
	}

	// Return the weighted average of the four surrounding AO samples.
	if ( totalWeight > 0.0001f )
	{
		return weightedAO / totalWeight;
	}

	// Thin geometry may have no matching low-resolution depth sample.
	const int2 nearestCoord = clamp( int2( round( aoPosition ) ), int2( 0 ), aoTextureSize - 1 );
	return ambientOcclusion.Load( int3( nearestCoord, 0 ) ).x;
}

// Rotate env.
public float3 rotateEnvironmentDirection( float3 p_direction )
{
	const float cosine = cos( uniforms.environmentRotation );
	const float sine   = sin( uniforms.environmentRotation );
	p_direction.xz	   = mul( p_direction.xz, float2x2( cosine, -sine, sine, cosine ) );

	return p_direction;
}

public float computeFogFactor( const float p_viewDepth )
{
	const float fogFar = max( uniforms.fogFar, uniforms.fogNear + 0.0001f );
	return smoothstep( uniforms.fogNear, fogFar, p_viewDepth ) * uniforms.fogDensity;
}

// Shade the background with either the environment map, fog, or a solid color.
public bool shadeBackground( const UnpackedData p_data, const float3 p_worldDirection, out float4 p_color )
{
	p_color = float4( 0.f );

	// Hit something, no background.
	if ( p_data.viewPosition.z != 0.f )
	{
		return false;
	}

	// Cubemap.
	if ( uniforms.environmentEnabled != 0u )
	{
		const float3 direction = rotateEnvironmentDirection( normalize( p_worldDirection ) );
		p_color				   = float4( environment.Sample( direction ).rgb * uniforms.skyboxIntensity, 1.f );
	}

	// Fog.
	else if ( uniforms.fogDensity != 0.f )
	{
		p_color = float4(
			lerp( uniforms.colorBackground.rgb, uniforms.colorFog.rgb, uniforms.fogDensity ), uniforms.colorBackground.a
		);
	}

	// Background.
	else
	{
		p_color = uniforms.colorBackground;
	}

	return true;
}

public float4 shade<L : ILighting>( const ShadingVertex p_input )
{
	const int2 texCoord = int2( p_input.position.xy );

	const UnpackedData data = unpackData( packedData, texCoord );
	float4			   background;
	if ( shadeBackground( data, p_input.worldDirection, background ) )
	{
		return background;
	}

	const float3 lightDirection
		= camera.isPerspective == 1 ? normalize( -data.viewPosition ) : float3( 0.f, 0.f, 1.f );
	const float	 lighting = L.compute( data, lightDirection );
	const float	 ao		  = sampleAmbientOcclusion( texCoord, data.viewPosition.z );
	const float	 fogFactor = computeFogFactor( -data.viewPosition.z );
	const float3 result
		= color.Load( int3( texCoord, 0 ) ).rgb * ao * lighting * uniforms.colorLight.rgb;

	return float4( lerp( result, uniforms.colorFog.rgb, fogFactor ), 1.f );
}
