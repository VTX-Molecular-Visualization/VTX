module vertex_attribute;

public float3 loadFloat3( StructuredBuffer<float> p_buffer, const uint p_index )
{
	return float3( p_buffer[ p_index * 3 ], p_buffer[ p_index * 3 + 1 ], p_buffer[ p_index * 3 + 2 ] );
}
