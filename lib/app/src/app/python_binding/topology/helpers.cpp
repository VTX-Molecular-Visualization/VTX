#include "app/python_binding/topology/helpers.hpp"
#include "app/helper/property.hpp"
#include "app/helper/scene.hpp"
#include "app/helper/system.hpp"
#include "app/python_binding/module.hpp"
#include <pybind11/pybind11.h>

namespace VTX::App::PythonBinding::Topology
{
	namespace py = pybind11;

	const Core::Struct::Topology & getTopology( const Entity p_entity )
	{
		if ( p_entity == InvalidEntity || not REG().all_of<Core::Struct::Topology>( p_entity ) )
		{
			throw py::value_error( "Invalid system" );
		}

		return REG().get<Core::Struct::Topology>( p_entity );
	}

	const Core::Struct::Molecules & getMolecules( const Entity p_entity )
	{
		if ( p_entity == InvalidEntity || not REG().all_of<Core::Struct::Molecules>( p_entity ) )
		{
			throw py::value_error( "Invalid system" );
		}

		return REG().get<Core::Struct::Molecules>( p_entity );
	}

	void validateSystem( const Entity p_entity )
	{
		synchronizeCopy( [ p_entity ]() { getTopology( p_entity ); } );
	}

	System getSystem( const std::string_view p_name )
	{
		Entity entity = Helper::Scene::getSystemByName( p_name );
		if ( entity == InvalidEntity )
		{
			entity = Helper::Scene::getSystemByPdb( p_name );
		}
		if ( entity == InvalidEntity )
		{
			entity = Helper::Scene::getSystemByFileName( p_name );
		}

		getTopology( entity );
		return { entity };
	}

	App::System::E_VISIBLE_STATE getVisibleState(
		const Entity			   p_entity,
		const SystemItem		   p_item,
		const std::optional<Index> p_index
	)
	{
		return synchronizeCopy(
			[ p_entity, p_item, p_index ]()
			{
				getTopology( p_entity );
				return Helper::System::getVisibleState( { p_entity, p_item, p_index } );
			}
		);
	}

	App::System::E_SELECTION_STATE getSelectionState(
		const Entity			   p_entity,
		const SystemItem		   p_item,
		const std::optional<Index> p_index
	)
	{
		return synchronizeCopy(
			[ p_entity, p_item, p_index ]()
			{
				getTopology( p_entity );
				return Helper::System::getSelectionState( { p_entity, p_item, p_index } );
			}
		);
	}

	bool isVisible( const Entity p_entity, const SystemItem p_item, const std::optional<Index> p_index )
	{ return getVisibleState( p_entity, p_item, p_index ) != App::System::E_VISIBLE_STATE::HIDDEN; }

	bool isFullyVisible( const Entity p_entity, const SystemItem p_item, const std::optional<Index> p_index )
	{ return getVisibleState( p_entity, p_item, p_index ) == App::System::E_VISIBLE_STATE::VISIBLE; }

	bool isSelected( const Entity p_entity, const SystemItem p_item, const std::optional<Index> p_index )
	{ return getSelectionState( p_entity, p_item, p_index ) != App::System::E_SELECTION_STATE::NONE; }

	bool isFullySelected( const Entity p_entity, const SystemItem p_item, const std::optional<Index> p_index )
	{ return getSelectionState( p_entity, p_item, p_index ) == App::System::E_SELECTION_STATE::FULL; }

	std::map<std::string, Core::Struct::PropertyValue> getProperties(
		const Entity	 p_entity,
		const SystemItem p_item,
		const Index		 p_index
	)
	{
		getTopology( p_entity );
		return Helper::Property::getValues( p_entity, p_item, p_index );
	}

	Core::Struct::PropertyValue getProperty(
		const Entity		p_entity,
		const SystemItem	p_item,
		const Index			p_index,
		const std::string & p_name
	)
	{
		getTopology( p_entity );

		std::optional<Core::Struct::PropertyValue> value
			= Helper::Property::getValue( p_entity, p_item, p_index, p_name );
		if ( not value )
		{
			throw py::key_error( "Unknown property: " + p_name );
		}
		return std::move( *value );
	}
} // namespace VTX::App::PythonBinding::Topology
