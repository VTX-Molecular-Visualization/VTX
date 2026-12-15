import camera;
import packed_data;

// Crytek (Crysis) like SSAO

// In.
Sampler2D<uint4> packedData;
Sampler2D		 noise;
Sampler2D		 depth;

struct Uniforms
{
	float intensity;
	float radius;
	float scale;
};

ConstantBuffer<Uniforms> uniforms;

static const float	BIAS			= 0.025f;
static const float3 aoKernel[ 16 ]	= { float3( -0.00033631022f, 0.0010243914f, 0.002448698f ),
										float3( 0.0034475655f, 0.0014735218f, 0.012867554f ),
										float3( 0.01098434f, -0.0017593445f, 0.016593954f ),
										float3( -0.021057466f, 0.0018550212f, 0.025669338f ),
										float3( 0.018788554f, 0.004227499f, 0.0294004f ),
										float3( -0.0067719393f, 0.009231464f, 0.013406272f ),
										float3( 0.08500118f, 0.00941014f, 0.04617175f ),
										float3( 0.055248156f, -0.076622084f, 0.0072870906f ),
										float3( 0.026444966f, 0.005659814f, 0.05082282f ),
										float3( -0.025307063f, -0.07054181f, 0.24715291f ),
										float3( -0.10994154f, -0.04454086f, 0.27159324f ),
										float3( -0.22478794f, -0.06995961f, 0.13159482f ),
										float3( -0.24298586f, 0.046245884f, 0.2124926f ),
										float3( 0.1463565f, 0.306015f, 0.4069092f ),
										float3( 0.18017945f, -0.15394086f, 0.4013861f ),
										float3( -0.444832f, 0.36629602f, 0.65063953f ) };
static const int	kernelSize		 = 16;
static const int	noiseTextureSize = 64;

[shader( "vertex" )]
float4 vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION ) : SV_Position
{
	return float4( inPosition, 1.f );
}

[shader( "fragment" )]
float fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	const int2 texPos = int2( p_fragCoord.xy * uniforms.scale );

	const UnpackedData data = unpackData( packedData, texPos );
	const float3	   pos	= data.viewPosition;

	// Adapt radius wrt depth: the deeper the fragment is, the larger the radius is.
	const float radius = -pos.z;

	const float3 randomVec = normalize( noise.Sample( float2( texPos ) / float( noiseTextureSize ) ).xyz );
	// Gram-Schmidt process.
	const float3	tangent	  = normalize( randomVec - data.normal * dot( randomVec, data.normal ) );
	const float3	bitangent = cross( data.normal, tangent );
	const float3x3 TBN		  = float3x3( tangent, bitangent, data.normal );

	float ao = 0.f;

	for ( int i = 0; i < kernelSize; ++i )
	{
		// Compute sample position.
		const float3 samplePos = mul( aoKernel[ i ], TBN ) * radius + pos;

		// Project sample position.
		float4 offset = mul( camera.matrixProjection, float4( samplePos, 1.f ) );
		offset.xy /= offset.w;
		offset.xy = offset.xy * 0.5f + 0.5f;

		// Get sample depth.
		float sampleDepth = -depth.Sample( offset.xy ).x;

		// Range check: ignore background.
		const float rangeCheck = sampleDepth == 0.f ? 0.f : smoothstep( 0.f, 1.f, radius / abs( pos.z - sampleDepth ) );
		ao += ( sampleDepth >= samplePos.z + BIAS ? 1.f : 0.f ) * rangeCheck;
	}

	ao = 1.f - ( ao / float( kernelSize ) );
	return pow( ao, uniforms.intensity );
}
