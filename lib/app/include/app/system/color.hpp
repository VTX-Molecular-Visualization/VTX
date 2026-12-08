#pragma once

#include <core/struct/topology.hpp>
#include <map>
#include <renderer/color.hpp>
#include <unordered_map>

namespace VTX::App::System
{
	/**
	 * @brief Default values.
	 */
	constexpr Renderer::E_COLOR_SCHEME					   COLOR_SCHEME_DEFAULT = Renderer::E_COLOR_SCHEME::ATOM;
	constexpr Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE COLOR_SCHEME_SECONDARY_STRUCTURE_DEFAULT
		= Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE::STRUCTURE;

	/**
	 * @brief Store atom color index in the current layout.
	 */
	struct Color
	{
		/**
		 * @brief Associates color schemes with lists of index ranges.
		 */
		std::unordered_map<Renderer::E_COLOR_SCHEME, Core::Struct::IndexRangeList> colorSchemeAtoms;

		/**
		 * @brief Associates custom renderer color indexes with lists of atom ranges.
		 */
		std::unordered_map<Renderer::ColorIndex, Core::Struct::IndexRangeList> customColorAtoms;

		/**
		 * @brief Associates custom renderer color indexes for carbon atoms with lists of atom ranges.
		 */
		std::unordered_map<Renderer::ColorIndex, Core::Struct::IndexRangeList> carbonCustomColorAtoms;

		/**
		 * @brief Associates secondary structure color schemes with lists of residue ranges.
		 */
		std::unordered_map<Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE, Core::Struct::IndexRangeList>
			colorSchemeSecondaryStructureResidues;

		/**
		 * @brief Associates custom renderer color indexes with lists of residue ranges.
		 */
		std::unordered_map<Renderer::ColorIndex, Core::Struct::IndexRangeList> customSecondaryStructureColorResidues;

		/**
		 * @brief Associate property colors with lists of atom ranges.
		 */
		std::map<Renderer::Color::PropertyColor, Core::Struct::IndexRangeList> propertyColorAtoms;
	};

	/**
	 * @brief Iterate over all atom range lists in a color object and apply a function to each.
	 */
	template<typename C, typename F>
	void forEachAtomRangeList( C & p_color, F && p_function )
	{
		for ( auto & [ _, rangeList ] : p_color.colorSchemeAtoms )
		{
			p_function( rangeList );
		}
		for ( auto & [ _, rangeList ] : p_color.customColorAtoms )
		{
			p_function( rangeList );
		}
		for ( auto & [ _, rangeList ] : p_color.carbonCustomColorAtoms )
		{
			p_function( rangeList );
		}
		for ( auto & [ _, rangeList ] : p_color.propertyColorAtoms )
		{
			p_function( rangeList );
		}
	}

} // namespace VTX::App::System
