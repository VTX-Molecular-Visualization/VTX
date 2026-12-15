module atom_attribute;

import vertex_attribute;

public static const uint FLAG_SELECTION = 1u;

public StructuredBuffer<float> atomPositions;
public ByteAddressBuffer	   atomColors;
public ByteAddressBuffer	   atomSymbols;
public StructuredBuffer<uint>  atomIds;
public ByteAddressBuffer	   atomFlags;
public ByteAddressBuffer	   atomRepresentations;

public struct Atom
{
	public float3 position;
	public uint	  color;
	public uint	  symbol;
	public uint	  id;
	public uint	  flags;
	public uint	  representation;
};

public Atom loadAtom( const uint p_index )
{
	Atom atom;
	atom.position		= loadFloat3( atomPositions, p_index );
	atom.color			= loadUInt16( atomColors, p_index );
	atom.symbol			= loadUInt8( atomSymbols, p_index );
	atom.id				= atomIds[ p_index ];
	atom.flags			= loadUInt8( atomFlags, p_index );
	atom.representation = loadUInt8( atomRepresentations, p_index );
	return atom;
}

public uint isSelected( const Atom p_atom )
{
	return p_atom.flags & ( 1u << FLAG_SELECTION );
}
