import packed_data;
import pixel_grid;
import texture_size;

// In.
Sampler2D<uint4> packedData;
Sampler2D		 color;

struct Uniforms
{
	uint size;
	uint background;
};

ConstantBuffer<Uniforms> uniforms;

[shader( "vertex" )]
float4 vertexMain( [[vk::location( 0 )]] float3 inPosition : POSITION ) : SV_Position
{
	return float4( inPosition, 1.f );
}

[shader( "fragment" )]
float4 fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	const int2	 texCoord = int2( p_fragCoord.xy );
	const float2 texSize  = float2( textureSize( color ) );

	const UnpackedData data = unpackData( packedData, texCoord );

	if ( uniforms.background == 0u && data.viewPosition.z == 0.f )
	{
		return color.Sample( float2( texCoord ) / texSize );
	}
	else
	{
		const int2 pixelCoord = snapToPixelGrid( texCoord, int( uniforms.size ) );
		return color.Sample( float2( pixelCoord ) / texSize );
	}
}
