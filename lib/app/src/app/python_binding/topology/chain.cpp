#include "app/python_binding/identity.hpp"
#include "app/python_binding/topology/actions.hpp"
#include "app/python_binding/topology/binding.hpp"
#include "app/python_binding/topology/helpers.hpp"

namespace VTX::App::PythonBinding::Topology
{
	namespace py = pybind11;

	namespace
	{
		void validateChainLocalRange( const Chain & p_chain, const Range & p_range )
		{
			if ( p_range.getLast() > getTopology( p_chain.entity ).getChainResidueCount( p_chain.index ) )
			{
				throw pybind11::index_error( "Index is outside of the chain." );
			}
		}

		void validateChainAtomLocalRange( const Chain & p_chain, const Range & p_range )
		{
			if ( p_range.getLast() > getTopology( p_chain.entity ).getChainAtomCount( p_chain.index ) )
			{
				throw pybind11::index_error( "Index is outside of the chain." );
			}
		}
	} // namespace

	System Chain::getSystem() const
	{
		getTopology( entity );
		return { entity };
	}

	ResidueCollection Chain::getResidues() const
	{ return { entity, RangeList( getTopology( entity ).getChainResidueRange( index ) ) }; }

	AtomCollection Chain::getAtoms() const
	{ return { entity, RangeList( getTopology( entity ).getChainAtomRange( index ) ) }; }

	Residue Chain::getResidue( const Index p_index ) const
	{
		validateChainLocalRange( *this, Range( p_index ) );
		return { entity, static_cast<Index>( getTopology( entity ).getChainFirstResidue( index ) + p_index ) };
	}

	Atom Chain::getAtom( const Index p_index ) const
	{
		validateChainAtomLocalRange( *this, Range( p_index ) );
		return { entity, static_cast<Index>( getTopology( entity ).getChainFirstAtom( index ) + p_index ) };
	}

	void bindChain( pybind11::module_ & p_module )
	{
		py::class_<Chain> binding( p_module, "Chain", "Handle to a chain of a system.", py::module_local() );
		bindStyle(
			binding,
			[]( const Chain & p_chain )
			{ return Target { p_chain.entity, SystemItem::CHAIN, RangeList( p_chain.index ) }; }
		);
		bindState<SystemItem::CHAIN>( binding );
		bindIdentity( binding );

		binding
			.def_property_readonly(
				"index", []( const Chain & p_chain ) { return p_chain.index; }, "Index in the system."
			)
			.def_property_readonly(
				"name",
				synchronized( []( const Chain & p_chain )
							  { return getTopology( p_chain.entity ).getChainName( p_chain.index ); } ),
				"Chain name."
			)
			.def_property_readonly(
				"residueCount",
				synchronized( []( const Chain & p_chain )
							  { return getTopology( p_chain.entity ).getChainResidueCount( p_chain.index ); } ),
				"Number of residues."
			)
			.def_property_readonly(
				"atomCount",
				synchronized( []( const Chain & p_chain )
							  { return getTopology( p_chain.entity ).getChainAtomCount( p_chain.index ); } ),
				"Number of atoms."
			)
			.def_property_readonly(
				"indexFirstResidue",
				synchronized( []( const Chain & p_chain )
							  { return getTopology( p_chain.entity ).getChainFirstResidue( p_chain.index ); } ),
				"System index of the first residue."
			)
			.def_property_readonly(
				"indexLastResidue",
				synchronized(
					[]( const Chain & p_chain )
					{
						const Range range = getTopology( p_chain.entity ).getChainResidueRange( p_chain.index );
						return static_cast<Index>( range.getLast() - 1 );
					}
				),
				"System index of the last residue."
			)
			.def_property_readonly(
				"indexFirstAtom",
				synchronized( []( const Chain & p_chain )
							  { return getTopology( p_chain.entity ).getChainFirstAtom( p_chain.index ); } ),
				"System index of the first atom."
			)
			.def_property_readonly(
				"indexLastAtom",
				synchronized(
					[]( const Chain & p_chain )
					{
						const Range range = getTopology( p_chain.entity ).getChainAtomRange( p_chain.index );
						return static_cast<Index>( range.getLast() - 1 );
					}
				),
				"System index of the last atom."
			)
			.def( "getSystem", synchronized( &Chain::getSystem ), "Return the parent system." )
			.def( "getResidues", synchronized( &Chain::getResidues ), "Return the residues." )
			.def( "getAtoms", synchronized( &Chain::getAtoms ), "Return the atoms." )
			.def(
				"getResidue",
				synchronized( &Chain::getResidue ),
				"Return a residue by its index in the chain. Raises IndexError if out of range.",
				py::arg( "index" )
			)
			.def(
				"getAtom",
				synchronized( &Chain::getAtom ),
				"Return an atom by its index in the chain. Raises IndexError if out of range.",
				py::arg( "index" )
			);
	}
} // namespace VTX::App::PythonBinding::Topology
