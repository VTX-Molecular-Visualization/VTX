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
float4 vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION ) : SV_Position
{
	return float4( inPosition, 1.f );
}

int2 depthTexCoord( const int2 p_texCoord )
{
	const int2 depthTextureSize = textureSize( depth );
	const int2 texCoord			= int2( ( float2( p_texCoord ) + 0.5f ) * uniforms.scale );
	return clamp( texCoord, int2( 0 ), depthTextureSize - 1 );
}

[shader( "fragment" )]
float fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	const int2 texCoord = int2( p_fragCoord.xy );

	const float inputCenter = color.Load( int3( texCoord, 0 ) ).x;
	const float depthCenter = depth.Load( int3( depthTexCoord( texCoord ), 0 ) ).x;
	const float blurSigma	= uniforms.size * 0.5f;
	const float blurFalloff = 1.f / ( 2.f * blurSigma * blurSigma );

	// Adapt sharpness wrt depth: the deeper the fragment is, the weaker the sharpness is.
	const float sharpness = max( 1.f, 64.f / depthCenter );

	float res	 = inputCenter;
	float weight = 1.f;

	// Compute blur contribution on each side in the given direction.
	for ( int i = 1; float( i ) <= uniforms.size; ++i )
	{
		const int2	uv			 = texCoord + i * uniforms.direction;
		const float inputCurrent = color.Load( int3( uv, 0 ) ).x;
		const float depthCurrent = depth.Load( int3( depthTexCoord( uv ), 0 ) ).x;

		const float depthDiff = ( depthCurrent - depthCenter ) * sharpness;

		const float w = exp2( mad( float( -( i * i ) ), blurFalloff, -depthDiff * depthDiff ) );

		res += inputCurrent * w;
		weight += w;
	}
	for ( int i = 1; float( i ) <= uniforms.size; ++i )
	{
		const int2	uv			 = texCoord - i * uniforms.direction;
		const float inputCurrent = color.Load( int3( uv, 0 ) ).x;
		const float depthCurrent = depth.Load( int3( depthTexCoord( uv ), 0 ) ).x;

		const float depthDiff = ( depthCurrent - depthCenter ) * sharpness;

		const float w = exp2( mad( float( -( i * i ) ), blurFalloff, -depthDiff * depthDiff ) );

		res += inputCurrent * w;
		weight += w;
	}

	// Apply blur.
	return res / weight;
}
