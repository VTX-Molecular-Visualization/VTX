module grid;

public uint globalInvocationHash( const uint3 p_globalInvocationId, const uint3 p_groupCount, const uint3 p_groupSize )
{
	const uint width  = p_groupCount.x * p_groupSize.x;
	const uint height = p_groupCount.y * p_groupSize.y;
	return p_globalInvocationId.x + p_globalInvocationId.y * width + p_globalInvocationId.z * width * height;
}

public uint3 gridPosition( const float3 p_worldPosition, const float3 p_worldOrigin, const float3 p_cellSize )
{
	return uint3( floor( ( p_worldPosition - p_worldOrigin ) / p_cellSize ) );
}

public uint3 gridPosition( const uint p_hash, const uint3 p_size )
{
	const uint z = p_hash / ( p_size.x * p_size.y );
	const uint r = p_hash % ( p_size.x * p_size.y );
	return uint3( r % p_size.x, r / p_size.x, z );
}

public float3 worldPosition( const uint3 p_gridPosition, const float3 p_worldOrigin, const float3 p_cellSize )
{
	return p_worldOrigin + ( float3( p_gridPosition ) + 0.5f ) * p_cellSize;
}

public float3 worldPosition(
	const uint	 p_hash,
	const uint3	 p_size,
	const float3 p_worldOrigin,
	const float3 p_cellSize
)
{
	return worldPosition( gridPosition( p_hash, p_size ), p_worldOrigin, p_cellSize );
}

public uint gridHash( const uint3 p_gridPosition, const uint3 p_size )
{
	return p_gridPosition.z * p_size.x * p_size.y + p_gridPosition.y * p_size.x + p_gridPosition.x;
}

public uint gridHash(
	const float3 p_worldPosition,
	const uint3	 p_size,
	const float3 p_worldOrigin,
	const float3 p_cellSize
)
{
	return gridHash( gridPosition( p_worldPosition, p_worldOrigin, p_cellSize ), p_size );
}
