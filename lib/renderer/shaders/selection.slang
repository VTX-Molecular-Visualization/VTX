import edge_detection;
import fullscreen;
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
float4 vertexMain( const uint p_vertexId : SV_VertexID ) : SV_Position
{
	return fullscreenPosition( p_vertexId );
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

		// Roberts cross operator for edge detection.
		const float edgeDepth = robertsCross( depthNeighbours );

		// Apply outline if edge depth is greater than threshold.
		return edgeDepth > threshold + 0.025f ? uniforms.color : color.Sample( texCoord );
	}
}
