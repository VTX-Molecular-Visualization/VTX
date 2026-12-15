module vertex_attribute;

public float3 loadFloat3( StructuredBuffer<float> p_buffer, const uint p_index )
{
	return float3( p_buffer[ p_index * 3 ], p_buffer[ p_index * 3 + 1 ], p_buffer[ p_index * 3 + 2 ] );
}

public uint loadUInt8( ByteAddressBuffer p_buffer, const uint p_index )
{
	return ( p_buffer.Load( p_index & ~3u ) >> ( ( p_index & 3u ) * 8u ) ) & 0xFFu;
}

public uint loadUInt16( ByteAddressBuffer p_buffer, const uint p_index )
{
	return ( p_buffer.Load( ( p_index * 2u ) & ~3u ) >> ( ( p_index & 1u ) * 16u ) ) & 0xFFFFu;
}
