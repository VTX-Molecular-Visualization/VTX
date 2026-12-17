#pragma once

#include <compare>
#include <core/struct/topology.hpp>
#include <map>
#include <renderer/color.hpp>
#include <string>
#include <unordered_map>
#include <util/color/gradient.hpp>

namespace VTX::App::System
{
	/**
	 * @brief Different color schemes to apply.
	 */
	enum struct E_COLOR_SCHEME : uint8_t
	{
		CHAIN,
		RESIDUE,
		ATOM,
		CUSTOM,
		CARBON_CHAIN,
		CARBON_CUSTOM,
		PROPERTY
	};

	enum struct E_COLOR_SCHEME_SECONDARY_STRUCTURE : uint8_t
	{
		STRUCTURE,
		CHAIN,
		RESIDUE,
		CUSTOM
	};

	/**
	 * @brief Gradient scale.
	 */
	enum struct E_GRADIENT_SCALE : uint8_t
	{
		LINEAR,
		LOG
	};

	/**
	 * @brief Property gradient layout.
	 */
	struct PropertyColor
	{
		std::string					property;
		Core::Struct::E_SYSTEM_ITEM scope;
		Util::Color::E_GRADIENT		gradient;
		E_GRADIENT_SCALE			scale = E_GRADIENT_SCALE::LINEAR;

		auto operator<=>( const PropertyColor & ) const = default;
	};

	/**
	 * @brief Default values.
	 */
	constexpr E_COLOR_SCHEME					 COLOR_SCHEME_DEFAULT = E_COLOR_SCHEME::ATOM;
	constexpr E_COLOR_SCHEME_SECONDARY_STRUCTURE COLOR_SCHEME_SECONDARY_STRUCTURE_DEFAULT
		= E_COLOR_SCHEME_SECONDARY_STRUCTURE::STRUCTURE;

	/**
	 * @brief Store atom color index in the current layout.
	 */
	struct Color
	{
		/**
		 * @brief Associates color schemes with lists of index ranges.
		 */
		std::unordered_map<E_COLOR_SCHEME, Core::Struct::IndexRangeList> colorSchemeAtoms;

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
		std::unordered_map<E_COLOR_SCHEME_SECONDARY_STRUCTURE, Core::Struct::IndexRangeList>
			colorSchemeSecondaryStructureResidues;

		/**
		 * @brief Associates custom renderer color indexes with lists of residue ranges.
		 */
		std::unordered_map<Renderer::ColorIndex, Core::Struct::IndexRangeList> customSecondaryStructureColorResidues;

		/**
		 * @brief Associate property colors with lists of atom ranges.
		 */
		std::map<PropertyColor, Core::Struct::IndexRangeList> propertyColorAtoms;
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
