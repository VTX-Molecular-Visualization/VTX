import fullscreen;
import texture_size;

// In.
Sampler2D color;

struct Uniforms
{
	float offsetRed;
	float offsetGreen;
	float offsetBlue;
};

ConstantBuffer<Uniforms> uniforms;

[shader( "vertex" )]
float4 vertexMain( const uint p_vertexId : SV_VertexID ) : SV_Position
{
	return fullscreenPosition( p_vertexId );
}

[shader( "fragment" )]
float4 fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	const int2	 texCoord  = int2( p_fragCoord.xy );
	const float2 texSize   = float2( textureSize( color ) );
	const float2 uv		   = float2( texCoord ) / texSize;
	const float2 direction = uv - float2( 0.5f );

	float4 result;
	result.r = color.Sample( uv + ( direction * float2( uniforms.offsetRed ) ) ).r;
	result.g = color.Sample( uv + ( direction * float2( uniforms.offsetGreen ) ) ).g;
	result.b = color.Sample( uv + ( direction * float2( uniforms.offsetBlue ) ) ).b;
	result.a = color.Sample( uv ).a;
	return result;
}
