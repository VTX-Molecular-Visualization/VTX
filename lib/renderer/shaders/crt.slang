import texture_size;

static const float PI = 3.1415926538f;

// In.
Sampler2D color;

struct Uniforms
{
	float2 curvature;
	float  ratio;
	float  opacityX;
	float  opacityY;
	float  roundness;
	float  opacityVignette;
	float  brightness;
};

ConstantBuffer<Uniforms> uniforms;

[shader( "vertex" )]
float4 vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION ) : SV_Position
{
	return float4( inPosition, 1.f );
}

float2 curveRemapUV( const float2 p_uv )
{
	float2 uv	  = p_uv * 2.f - 1.f;
	float2 offset = abs( uv.yx ) / float2( uniforms.curvature.x, uniforms.curvature.y );
	uv			  = uv + uv * offset * offset;
	uv			  = uv * 0.5f + 0.5f;
	return uv;
}

float4 intensityScanLine( const float p_uv, const float p_resolution, const float p_opacity )
{
	float intensity = sin( p_uv * p_resolution * PI * 2.f );
	intensity		= ( ( 0.5f * intensity ) + 0.5f ) * 0.9f + 0.1f;

	return float4( float3( pow( intensity, p_opacity ) ), 1.f );
}

float4 intensityVignette( const float p_uv, const float p_resolution )
{
	const float intensity = clamp(
		pow( p_uv * ( 1.f - p_uv ) * p_resolution / uniforms.roundness, uniforms.opacityVignette ), 0.f, 1.f
	);

	return float4( float3( intensity ), 1.f );
}

[shader( "fragment" )]
float4 fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	const int2	 texCoord	= int2( p_fragCoord.xy );
	const float2 texSize	= float2( textureSize( color ) );
	const float2 uvRemapped = curveRemapUV( float2( texCoord ) / texSize );

	if ( uvRemapped.x < 0.f || uvRemapped.y < 0.f || uvRemapped.x > 1.f || uvRemapped.y > 1.f )
	{
		return float4( 0.f, 0.f, 0.f, 0.f );
	}
	else
	{
		const int  size		   = int( 1.f / uniforms.ratio );
		const int2 sampleCoord = texCoord - ( texCoord % size ) + int2( size / 2 );

		float4 result = color.Sample( curveRemapUV( float2( sampleCoord ) / texSize ) );

		result *= intensityScanLine( uvRemapped.x, texSize.y, uniforms.opacityY );
		result *= intensityScanLine( uvRemapped.y, texSize.x, uniforms.opacityX );

		result *= intensityVignette( uvRemapped.x, texSize.y );
		result *= intensityVignette( uvRemapped.y, texSize.x );

		result *= float4( float3( uniforms.brightness ), 1.f );

		return result;
	}
}
