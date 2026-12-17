#pragma once

#include "app/ecs.hpp"
#include "app/scene/tag_root.hpp"
#include "app/system/color.hpp"
#include "app/system/selection.hpp"
#include "app/system/visibility.hpp"
#include <core/struct/topology.hpp>
#include <util/math/grid.hpp>
#include <util/type_traits.hpp>

/**
 * @brief Request data from entity, READ-ONLY.
 */
namespace VTX::App::Helper::System
{
	/**
	 * @brief Get the atom range list of an item.
	 */
	Core::Struct::IndexRangeList getAtomRangeList(
		Entity								 p_ent,
		Core::Struct::E_SYSTEM_ITEM			 p_item,
		const Core::Struct::IndexRangeList & p_ranges = {}
	);

	/**
	 * @brief Get the residue range list of an item.
	 */
	Core::Struct::IndexRangeList getResidueRangeList(
		Entity								 p_ent,
		Core::Struct::E_SYSTEM_ITEM			 p_item,
		const Core::Struct::IndexRangeList & p_ranges = {}
	);

	/**
	 * @brief Struct that describes a system item.
	 */
	struct SystemItemView
	{
		Entity						entity = InvalidEntity;
		Core::Struct::E_SYSTEM_ITEM item   = Core::Struct::E_SYSTEM_ITEM::SYSTEM;
		std::optional<Index>		index  = std::nullopt;
	};

	/**
	 * @brief Get current atom position in system-local coordinates.
	 */
	Vec3f getAtomPosition( Entity p_entity, Index p_atom );

	/**
	 * @brief Get system atom grid.
	 */
	const Util::Math::Grid<Index> & getAtomGrid( Entity p_entity );

	/**
	 * @brief Mark system grid as invalid.
	 */
	void invalidateAtomGrid( Entity p_entity );

	/**
	 * @brief Get the visibility state of an item.
	 */
	App::System::E_VISIBLE_STATE getVisibleState( const SystemItemView & );

	/**
	 * @brief Get the selection state of an item.
	 */
	App::System::E_SELECTION_STATE getSelectionState( const SystemItemView & );

	/**
	 * @brief Get the color scheme of an item (nothing if multiples).
	 */
	std::optional<App::System::E_COLOR_SCHEME> getColorScheme( const SystemItemView & );

	/**
	 * @brief Get the color of an item (nothing if multiples).
	 */
	std::optional<App::System::PropertyColor> getPropertyColor( const SystemItemView & );

	/**
	 * @brief Get the secondary structure color scheme of an item (nothing if multiples).
	 */
	std::optional<App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE> getSecondaryStructureColorScheme(
		const SystemItemView &
	);

	/**
	 * @brief Count all atoms assigned in the color component.
	 */
	size_t countAssignedColorAtoms( const App::System::Color & );

	/**
	 * @brief Count all residues assigned in the secondary structure color component.
	 */
	size_t countAssignedSecondaryStructureResidues( const App::System::Color & );

	/**
	 * @brief Check if an item is a color scheme root.
	 */
	bool isColorSchemeRoot( const SystemItemView & );

	/**
	 * @brief Get the representation of an item (nothing if multiples).
	 */
	std::optional<Entity> getRepresentation( const SystemItemView & );

	/**
	 * @brief Check if an item is a representation root.
	 */
	bool isRepresentationRoot( const SystemItemView & );

} // namespace VTX::App::Helper::System
