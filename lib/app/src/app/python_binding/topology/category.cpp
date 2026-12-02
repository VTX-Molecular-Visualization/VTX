#include "app/python_binding/identity.hpp"
#include "app/python_binding/topology/actions.hpp"
#include "app/python_binding/topology/binding.hpp"
#include "app/python_binding/topology/helpers.hpp"
#include <core/chemdb/category.hpp>

namespace VTX::App::PythonBinding::Topology
{
	namespace py = pybind11;

	System Category::getSystem() const
	{
		getTopology( entity );
		return { entity };
	}

	ResidueCollection Category::getResidues() const
	{
		RangeList ranges;
		for ( const Index residue :
			  getTopology( entity ).getCategoryResidues( static_cast<Core::ChemDB::Category::TYPE>( index ) ) )
		{
			ranges.addValue( residue );
		}
		return { entity, ranges };
	}

	AtomCollection Category::getAtoms() const
	{ return { entity, getTopology( entity ).getCategoryAtomRangeList( index ) }; }

	void bindCategory( pybind11::module_ & p_module )
	{
		py::class_<Category> binding(
			p_module,
			"Category",
			"Handle to a residue category of a system (polymer, ligand, water...).",
			py::module_local()
		);
		bindStyle(
			binding,
			[]( const Category & p_category )
			{ return Target { p_category.entity, SystemItem::CATEGORY, RangeList( p_category.index ) }; }
		);
		bindState<SystemItem::CATEGORY>( binding );
		bindIdentity( binding );

		binding
			.def_property_readonly(
				"index", []( const Category & p_category ) { return p_category.index; }, "Index in the system."
			)
			.def_property_readonly(
				"name",
				[]( const Category & p_category )
				{ return std::string( Core::ChemDB::Category::TYPE_STR[ p_category.index ] ); },
				"Category name."
			)
			.def_property_readonly(
				"residueCount",
				synchronized( []( const Category & p_category ) { return p_category.getResidues().ranges.size(); } ),
				"Number of residues."
			)
			.def_property_readonly(
				"atomCount",
				synchronized( []( const Category & p_category ) { return p_category.getAtoms().ranges.size(); } ),
				"Number of atoms."
			)
			.def( "getSystem", synchronized( &Category::getSystem ), "Return the parent system." )
			.def( "getResidues", synchronized( &Category::getResidues ), "Return the residues." )
			.def( "getAtoms", synchronized( &Category::getAtoms ), "Return the atoms." );
	}
} // namespace VTX::App::PythonBinding::Topology
