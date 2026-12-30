import edge_detection;
import fullscreen;
import packed_data;
import texture_size;

// In.
Sampler2D<uint4> packedData;
Sampler2D		 color;
Sampler2D		 depth;
Sampler2D		 transparentSelection;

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

float selectedDepth( const int2 p_texCoord )
{
	const int3	texel			 = int3( clamp( p_texCoord, int2( 0 ), textureSize( depth ) - 1 ), 0 );
	const int2	transparentTexel = min( texel.xy, textureSize( transparentSelection ) - 1 );
	const float inverseDistance	 = transparentSelection.Load( int3( transparentTexel, 0 ) ).x;
	if ( inverseDistance > 0.f )
	{
		return 1.f / inverseDistance;
	}

	return unpackData( packedData, texel.xy ).selected != 0u ? depth.Load( texel ).x : 0.f;
}

[shader( "fragment" )]
float4 fragmentMain( float4 p_fragCoord : SV_Position ) : SV_Target0
{
	const int2 texPos = int2( p_fragCoord.xy );

	// Get current pixel depth.
	const float depthCenter = selectedDepth( texPos );

	const float2 texCoord = p_fragCoord.xy / float2( textureSize( depth ) );
	if ( depthCenter == 0.f )
	{
		return color.Sample( texCoord );
	}
	else
	{
		// Get cross neighbor depth
		const float4 depthNeighbours = float4( selectedDepth( texPos + int2( -1, -1 ) ),
											   selectedDepth( texPos + int2( -1, 1 ) ),
											   selectedDepth( texPos + int2( 1, 1 ) ),
											   selectedDepth( texPos + int2( 1, -1 ) ) );

		// Compute threshold wrt depth
		// TODO: allow the user to control it
		const float threshold = 0.1f * max( 1.f, depthCenter );

		// Roberts cross operator for edge detection.
		const float edgeDepth = robertsCross( depthNeighbours );

		// Apply outline if edge depth is greater than threshold.
		return edgeDepth > threshold + 0.025f ? uniforms.color : color.Sample( texCoord );
	}
}
