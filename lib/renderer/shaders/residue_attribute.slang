module residue_attribute;

import vertex_attribute;

public StructuredBuffer<float> residuePositions;
public StructuredBuffer<float> residueDirections;
public ByteAddressBuffer	   residueTypes;
public ByteAddressBuffer	   residueColors;
public StructuredBuffer<uint>  residueIds;
public ByteAddressBuffer	   residueFlags;
public ByteAddressBuffer	   residueRepresentations;

public struct Residue
{
	public float4 position;
	public float3 direction;
	public uint	  type;
	public uint	  color;
	public uint	  id;
	public uint	  flags;
	public uint	  representation;
};

public Residue loadResidue( const uint p_index )
{
	Residue residue;
	residue.position	   = loadFloat4( residuePositions, p_index );
	residue.direction	   = loadFloat3( residueDirections, p_index );
	residue.type		   = loadUInt8( residueTypes, p_index );
	residue.color		   = loadUInt16( residueColors, p_index );
	residue.id			   = residueIds[ p_index ];
	residue.flags		   = loadUInt8( residueFlags, p_index );
	residue.representation = loadUInt8( residueRepresentations, p_index );
	return residue;
}

public uint isSelected( const Residue p_residue )
{
	return p_residue.flags & ( 1u << FLAG_SELECTION );
}
