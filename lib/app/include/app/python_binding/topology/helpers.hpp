#pragma once

#include "app/python_binding/topology/types.hpp"
#include <app/system/selection.hpp>
#include <app/system/visibility.hpp>
#include <core/struct/molecule.hpp>
#include <core/struct/property.hpp>
#include <map>
#include <optional>
#include <string>

namespace VTX::App::PythonBinding::Topology
{
	/**
	 * @brief Get the topology from entity.
	 */
	const Core::Struct::Topology & getTopology( Entity p_entity );

	/**
	 * @brief Get the molecules from entity.
	 */
	const Core::Struct::Molecules & getMolecules( Entity p_entity );

	/**
	 *  @brief Throw exception if invalid.
	 */
	void validateSystem( Entity p_entity );

	/**
	 * @brief Get the system from name first, then pdb, then file name.
	 */
	System getSystem( std::string_view p_name );

	/**
	 * @brief Get the visible state.
	 */
	App::System::E_VISIBLE_STATE getVisibleState( Entity p_entity, SystemItem p_item, std::optional<Index> p_index );
	bool						 isVisible( Entity p_entity, SystemItem p_item, std::optional<Index> p_index );
	bool						 isFullyVisible( Entity p_entity, SystemItem p_item, std::optional<Index> p_index );

	/**
	 * @brief Get the selection state.
	 */
	App::System::E_SELECTION_STATE getSelectionState(
		Entity				 p_entity,
		SystemItem			 p_item,
		std::optional<Index> p_index
	);
	bool isSelected( Entity p_entity, SystemItem p_item, std::optional<Index> p_index );
	bool isFullySelected( Entity p_entity, SystemItem p_item, std::optional<Index> p_index );

	/**
	 * @brief Get the properties of a system.
	 */
	std::map<std::string, Core::Struct::PropertyValue> getProperties( Entity, SystemItem, Index );

	/**
	 * @brief Get a property of a system.
	 */
	Core::Struct::PropertyValue getProperty( Entity, SystemItem, Index, const std::string & );

} // namespace VTX::App::PythonBinding::Topology
