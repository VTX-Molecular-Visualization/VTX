module fullscreen;

public float4 fullscreenPosition( const uint p_vertexId )
{
	const float2 position = float2( ( p_vertexId << 1 ) & 2, p_vertexId & 2 );
	return float4( position * 2.f - 1.f, 0.f, 1.f );
}
