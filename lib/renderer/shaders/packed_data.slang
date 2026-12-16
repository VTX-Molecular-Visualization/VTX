module packed_data;

public struct UnpackedData
{
	public float3 viewPosition;
	public float3 normal;
	public uint	  selected;
};

float2 unpackHalf2x16( const uint p_value )
{
	return float2( f16tof32( p_value & 0xFFFFu ), f16tof32( p_value >> 16u ) );
}

uint packHalf2x16( const float2 p_value )
{
	return f32tof16( p_value.x ) | ( f32tof16( p_value.y ) << 16u );
}

public uint4 packData( const float3 p_viewPosition, const float3 p_normal, const uint p_selected )
{
	return uint4( packHalf2x16( p_viewPosition.xy ),
				  packHalf2x16( float2( p_viewPosition.z, p_normal.x ) ),
				  packHalf2x16( p_normal.yz ),
				  packHalf2x16( float2( p_selected, 0.f ) ) );
}

public UnpackedData unpackData( Sampler2D<uint4> p_in, const int2 p_px )
{
	const uint4	 data = p_in.Load( int3( p_px, 0 ) );
	UnpackedData result;
	float2		 tmp	= unpackHalf2x16( data.y );
	result.viewPosition = float3( unpackHalf2x16( data.x ), tmp.x );
	result.normal		= float3( tmp.y, unpackHalf2x16( data.z ) );
	tmp					= unpackHalf2x16( data.w );
	result.selected		= uint( tmp.x );
	return result;
}
