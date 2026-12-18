import fullscreen;
import texture_size;

// In.
Sampler2D color;
Sampler2D depth;

struct Uniforms
{
	int2  direction;
	float size;
	float scale;
};

ConstantBuffer<Uniforms> uniforms;

[shader( "vertex" )]
float4 vertexMain( const uint p_vertexId : SV_VertexID ) : SV_Position
{
	return fullscreenPosition( p_vertexId );
}

int2 depthTexCoord( const int2 p_texCoord )
{
	const int2 depthTextureSize = textureSize( depth );
	const int2 texCoord			= int2( ( float2( p_texCoord ) + 0.5f ) * uniforms.scale );
	return clamp( texCoord, int2( 0 ), depthTextureSize - 1 );
}

struct BlurAccumulator
{
	float depthCenter;
	float sharpness;
	float falloff;
	float result;
	float weight;

	[mutating]
	void accumulate( const int2 p_texCoord, const int2 p_step )
	{
		for ( int i = 1; float( i ) <= uniforms.size; ++i )
		{
			const int2	uv			 = p_texCoord + i * p_step;
			const float inputCurrent = color.Load( int3( uv, 0 ) ).x;
			const float depthCurrent = depth.Load( int3( depthTexCoord( uv ), 0 ) ).x;

			const float depthDiff = ( depthCurrent - depthCenter ) * sharpness;

			const float w = exp2( mad( float( -( i * i ) ), falloff, -depthDiff * depthDiff ) );

			result += inputCurrent * w;
			weight += w;
		}
	}
};

[shader( "fragment" )]
float fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	const int2 texCoord = int2( p_fragCoord.xy );

	const float blurSigma = uniforms.size * 0.5f;

	BlurAccumulator blur;
	blur.depthCenter = depth.Load( int3( depthTexCoord( texCoord ), 0 ) ).x;
	blur.falloff	 = 1.f / ( 2.f * blurSigma * blurSigma );

	// Adapt sharpness wrt depth: the deeper the fragment is, the weaker the sharpness is.
	blur.sharpness = max( 1.f, 64.f / blur.depthCenter );

	blur.result = color.Load( int3( texCoord, 0 ) ).x;
	blur.weight = 1.f;

	// Compute blur contribution on each side in the given direction.
	blur.accumulate( texCoord, uniforms.direction );
	blur.accumulate( texCoord, -uniforms.direction );

	// Apply blur.
	return blur.result / blur.weight;
}
