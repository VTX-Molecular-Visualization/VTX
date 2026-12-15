import packed_data;
import texture_size;

// In.
Sampler2D<uint4> packedData;
Sampler2D		 color;
Sampler2D		 depth;

struct Uniforms
{
	float4 color;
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
	const int2 texPos = int2( p_fragCoord.xy );

	const UnpackedData data = unpackData( packedData, texPos );

	const float2 texCoord = p_fragCoord.xy / float2( textureSize( depth ) );
	if ( data.selected == 0 )
	{
		return color.Sample( texCoord );
	}
	else
	{
		// Get current pixel depth.
		const float depthCenter = depth.SampleBias( texCoord, 0.f ).x;
		// Get cross neighbor depth
		const float4 depthNeighbours
			= depth.GatherRed( texCoord, int2( -1, -1 ), int2( -1, 1 ), int2( 1, 1 ), int2( 1, -1 ) );

		// Compute threshold wrt depth
		// TODO: allow the user to control it
		const float threshold = 0.1f * max( 1.f, depthCenter );

		// Compute depth difference in cross: no need abs because squared for edge depth.
		const float depthDiff0 = depthNeighbours.x - depthNeighbours.z;
		const float depthDiff1 = depthNeighbours.y - depthNeighbours.w;

		// Roberts cross operator for edge detection.
		const float edgeDepth = sqrt( depthDiff0 * depthDiff0 + depthDiff1 * depthDiff1 );

		// Apply outline if edge depth is greater than threshold.
		return edgeDepth > threshold + 0.025f ? uniforms.color : color.Sample( texCoord );
	}
}
