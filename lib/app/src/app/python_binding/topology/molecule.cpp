#include "app/python_binding/identity.hpp"
#include "app/python_binding/topology/actions.hpp"
#include "app/python_binding/topology/binding.hpp"
#include <app/python_binding/topology/helpers.hpp>
#include <app/python_binding/topology/types.hpp>
#include <app/services.hpp>
#include <core/struct/molecule.hpp>
#include <pybind11/pybind11.h>
#include <util/ecs.hpp>

namespace VTX::App::PythonBinding::Topology
{
	namespace py	= pybind11;
	using Molecules = Core::Struct::Molecules;

	System Molecule::getSystem() const
	{
		getTopology( entity );
		return { entity };
	}

	ResidueCollection Molecule::getResidues() const
	{
		const Molecules & molecules = PythonBinding::Topology::getMolecules( entity );

		const Core::Struct::Topology & topology = getTopology( entity );
		if ( molecules.noBonds )
		{
			return ResidueCollection { entity, RangeList { topology.getAtomResidueIndex( index ) } };
		}
		if ( molecules.molecules.size() <= index )
		{
			throw py::value_error( "Invalid molecule index" );
		}
		ResidueCollection					 out { entity };
		const Core::Struct::IndexRangeList & molecule = *std::next( molecules.molecules.begin(), index );
		for ( const Index & it_atomIdx : molecule )
		{
			out.ranges.addValue( topology.getAtomResidueIndex( it_atomIdx ) );
		}
		return out;
	}

	AtomCollection Molecule::getAtoms() const
	{
		const Molecules & molecules = PythonBinding::Topology::getMolecules( entity );
		if ( molecules.noBonds )
		{
			return AtomCollection { entity, RangeList { index } };
		}
		if ( molecules.molecules.size() <= index )
		{
			throw py::value_error( "Invalid molecule index" );
		}
		return AtomCollection { entity, *std::next( molecules.molecules.begin(), index ) };
	}

	namespace
	{
		Index getAtomCount( const Molecule & p_molecule )
		{
			const Molecules & molecules = PythonBinding::Topology::getMolecules( p_molecule.entity );
			if ( molecules.noBonds )
			{
				return 1;
			}
			if ( molecules.molecules.size() <= p_molecule.index )
			{
				throw py::value_error( "Invalid molecule index" );
			}
			return std::next( molecules.molecules.begin(), p_molecule.index )->count();
		}
	} // namespace

	void bindMolecule( pybind11::module_ & p_module )
	{
		py::class_<Molecule> binding( p_module, "Molecule", "Handle to a molecule of a system.", py::module_local() );
		bindStyle(
			binding,
			[]( const Molecule & p_molecule )
			{ return Target { p_molecule.entity, SystemItem::MOLECULE, RangeList( p_molecule.index ) }; }
		);
		bindState<SystemItem::MOLECULE>( binding );
		bindIdentity( binding );
		bindProperties<SystemItem::MOLECULE>( binding );

		binding
			.def_property_readonly(
				"index", []( const Molecule & p_molecule ) { return p_molecule.index; }, "Index in the system."
			)
			.def_property_readonly(
				"atomCount",
				synchronized( []( const Molecule & p_molecule ) { return getAtomCount( p_molecule ); } ),
				"Number of atoms."
			)
			.def( "getSystem", synchronized( &Molecule::getSystem ), "Return the parent system." )
			.def( "getResidues", synchronized( &Molecule::getResidues ), "Return the residues." )
			.def( "getAtoms", synchronized( &Molecule::getAtoms ), "Return the atoms." );
	}
} // namespace VTX::App::PythonBinding::Topology