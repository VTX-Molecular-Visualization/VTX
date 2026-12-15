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
