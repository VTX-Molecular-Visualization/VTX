module common;

import camera;

// In.
public Sampler2D<uint4> packedData;
public Sampler2D		noise;
public Sampler2D		depth;

public struct Uniforms
{
	public float intensity;
	public float radius;
	public float scale;
};

public ConstantBuffer<Uniforms> uniforms;

public static const int noiseTextureSize = 64;

public interface IAmbientOcclusion
{
	static float compute( const int2 p_texPos );
};

public int2 ambientOcclusionTexPos( const float4 p_fragCoord ) { return int2( p_fragCoord.xy * uniforms.scale ); }

public float4 sampleNoise( const int2 p_texPos )
{
	return noise.Sample( float2( p_texPos ) / float( noiseTextureSize ) );
}

// Gram-Schmidt process.
public float3x3 buildTBN( const float3 p_normal, const float3 p_randomVec )
{
	const float3 tangent   = normalize( p_randomVec - p_normal * dot( p_randomVec, p_normal ) );
	const float3 bitangent = cross( p_normal, tangent );
	return float3x3( tangent, bitangent, p_normal );
}

// Project sample position.
public float2 projectToTexCoord( const float3 p_viewPosition )
{
	float4 offset = mul( camera.matrixProjection, float4( p_viewPosition, 1.f ) );
	offset.xy /= offset.w;
	return offset.xy * 0.5f + 0.5f;
}

public float ambientOcclusion<A : IAmbientOcclusion>( const float4 p_fragCoord )
{
	return pow( A.compute( ambientOcclusionTexPos( p_fragCoord ) ), uniforms.intensity );
}
