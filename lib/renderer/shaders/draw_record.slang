module draw_record;

static const uint DRAW_RECORD_COMMANDS_OFFSET = 16u;
static const uint DRAW_RECORD_SIZE			  = 32u;

public struct DrawIndexedRecord
{
	public uint indexCount;
	public uint instanceCount;
	public uint firstIndex;
	public int	baseVertex;
	public uint baseInstance;
	public uint idModel;
	public uint data0;
	public uint data1;
};

public struct DrawRecord
{
	public uint vertexCount;
	public uint instanceCount;
	public uint firstVertex;
	public uint baseInstance;
	public uint idModel;
	public uint vertexOffset;
	public uint data0;
	public uint data1;
};

public ByteAddressBuffer draws;

public DrawRecord loadDrawRecord( const uint p_index )
{
	return draws.Load<DrawRecord>( DRAW_RECORD_COMMANDS_OFFSET + p_index * DRAW_RECORD_SIZE );
}

public DrawIndexedRecord loadDrawIndexedRecord( const uint p_index )
{
	return draws.Load<DrawIndexedRecord>( DRAW_RECORD_COMMANDS_OFFSET + p_index * DRAW_RECORD_SIZE );
}
