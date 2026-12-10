#pragma once

#include "app/helper/system.hpp"
#include "app/system/selection.hpp"
#include <core/struct/topology.hpp>
#include <util/chrono.hpp>
#include <util/logger.hpp>
#include <util/type_traits.hpp>
#include <util/types.hpp>
#include <utility>

namespace VTX::App::Action::Selection
{
	/**
	 * @brief Patch selection if different from current selection to avoid unnecessary updates.
	 */
	inline void patchSelection( const Entity p_ent, Util::Math::BitSet p_atoms )
	{
		auto &		 reg	   = REG();
		const auto & selection = reg.get<App::System::Selection>( p_ent );
		if ( selection.atoms == p_atoms )
		{
			return;
		}

		reg.patch<App::System::Selection>(
			p_ent, [ &p_atoms ]( App::System::Selection & p_selection ) { p_selection.atoms = std::move( p_atoms ); }
		);
	}

	/**
	 * @brief Set item selection.
	 */
	struct SetSelected
	{
		void execute(
			Entity								 p_ent,
			Core::Struct::E_SYSTEM_ITEM			 p_item,
			const Core::Struct::IndexRangeList & p_ranges	= {},
			bool								 p_selected = true,
			bool								 p_append	= false
		);
	};

	struct SelectAll
	{
		void execute();
	};

	/**
	 * @brief Clear selection.
	 */

	struct Clear
	{
		/**
		 * @brief For all systems.
		 */
		void execute();

		/**
		 * @brief Clear mode.
		 */
		enum struct E_MODE : uint8_t
		{
			THIS,
			OTHERS
		};

		/**
		 * @brief For a specific system.
		 */
		void execute( Entity, E_MODE );
	};

	enum struct E_GRANULARITY : uint8_t
	{
		ATOM,
		RESIDUE,
		CHAIN,
		SYSTEM,
		MOLECULE
	};

	/**
	 * @brief Pick item at mouse position.
	 */
	struct Pick
	{
		void execute( const Vec2i &, E_GRANULARITY = E_GRANULARITY::RESIDUE, bool = false );
	};

	/**
	 * @brief Select whole residues from selected atoms.
	 * Only visible atoms are added.
	 */
	struct ExtendSelectionToResidue
	{
		void execute();
	};

	/**
	 * @brief Select whole molecules from selected atoms.
	 * Only visible atoms are added.
	 */
	struct ExtendSelectionToMolecule
	{
		void execute(); // TODO
	};

	/**
	 * @brief Invert current selection.
	 */
	struct InvertSelection
	{
		void execute();
	};

	/**
	 * @brief Extend current selection to given distance (angstrom).
	 * Only visible atoms are added.
	 */
	struct ExtendSelection
	{
		void execute( float p_distance );
	};
} // namespace VTX::App::Action::Selection
