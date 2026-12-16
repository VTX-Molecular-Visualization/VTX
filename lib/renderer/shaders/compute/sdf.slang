module sdf;

import compute.grid;

public float sphereDistance( const float3 p_position, const float3 p_center, const float p_radius )
{
	return distance( p_position, p_center ) - p_radius;
}

float loadValue( StructuredBuffer<float> p_values, const uint3 p_size, const int3 p_gridPosition )
{
	return p_values[ gridHash( uint3( clamp( p_gridPosition, int3( 0 ), int3( p_size ) - 1 ) ), p_size ) ];
}

public float sampleGrid(
	StructuredBuffer<float> p_values,
	const uint3				p_size,
	const float3			p_worldPosition,
	const float3			p_worldOrigin,
	const float3			p_cellSize
)
{
	const float3 position = ( p_worldPosition - p_worldOrigin ) / p_cellSize - 0.5f;
	const float3 base	  = floor( position );
	const float3 t		  = position - base;
	const int3	 cell	  = int3( base );

	const float c000 = loadValue( p_values, p_size, cell );
	const float c100 = loadValue( p_values, p_size, cell + int3( 1, 0, 0 ) );
	const float c010 = loadValue( p_values, p_size, cell + int3( 0, 1, 0 ) );
	const float c110 = loadValue( p_values, p_size, cell + int3( 1, 1, 0 ) );
	const float c001 = loadValue( p_values, p_size, cell + int3( 0, 0, 1 ) );
	const float c101 = loadValue( p_values, p_size, cell + int3( 1, 0, 1 ) );
	const float c011 = loadValue( p_values, p_size, cell + int3( 0, 1, 1 ) );
	const float c111 = loadValue( p_values, p_size, cell + int3( 1, 1, 1 ) );

	const float c00 = lerp( c000, c100, t.x );
	const float c10 = lerp( c010, c110, t.x );
	const float c01 = lerp( c001, c101, t.x );
	const float c11 = lerp( c011, c111, t.x );
	return lerp( lerp( c00, c10, t.y ), lerp( c01, c11, t.y ), t.z );
}

public float3 gradient(
	StructuredBuffer<float> p_values,
	const uint3				p_size,
	const float3			p_worldPosition,
	const float3			p_worldOrigin,
	const float3			p_cellSize
)
{
	const float3 dx = float3( p_cellSize.x, 0.f, 0.f );
	const float3 dy = float3( 0.f, p_cellSize.y, 0.f );
	const float3 dz = float3( 0.f, 0.f, p_cellSize.z );

	return float3( sampleGrid( p_values, p_size, p_worldPosition + dx, p_worldOrigin, p_cellSize )
					   - sampleGrid( p_values, p_size, p_worldPosition - dx, p_worldOrigin, p_cellSize ),
				   sampleGrid( p_values, p_size, p_worldPosition + dy, p_worldOrigin, p_cellSize )
					   - sampleGrid( p_values, p_size, p_worldPosition - dy, p_worldOrigin, p_cellSize ),
				   sampleGrid( p_values, p_size, p_worldPosition + dz, p_worldOrigin, p_cellSize )
					   - sampleGrid( p_values, p_size, p_worldPosition - dz, p_worldOrigin, p_cellSize ) )
		   / ( 2.f * p_cellSize );
}

public float3 normal(
	StructuredBuffer<float> p_values,
	const uint3				p_size,
	const float3			p_worldPosition,
	const float3			p_worldOrigin,
	const float3			p_cellSize
)
{
	return normalize( gradient( p_values, p_size, p_worldPosition, p_worldOrigin, p_cellSize ) );
}
