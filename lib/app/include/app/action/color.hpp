#pragma once

#include "app/ecs.hpp"
#include "app/system/color.hpp"
#include <core/struct/topology.hpp>
#include <renderer/color.hpp>
#include <vector>

namespace VTX::App::Action::Color
{
	/**
	 * @brief Set item color scheme.
	 */
	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	struct Add
	{
		void execute(
			const Entity						 p_ent,
			const Renderer::E_COLOR_SCHEME		 p_scheme,
			const Core::Struct::IndexRangeList & p_ranges = {}
		);
		void execute(
			const Entity					 p_ent,
			const Renderer::E_COLOR_SCHEME	 p_scheme,
			const Core::Struct::IndexRange & p_range
		);
		void execute(
			const Entity				   p_ent,
			const Renderer::E_COLOR_SCHEME p_scheme,
			const std::vector<Index> &	   p_values
		);
		void execute( const Entity p_ent, const Renderer::E_COLOR_SCHEME p_scheme, const Index p_value );

		void execute(
			const Entity						 p_ent,
			const Renderer::E_COLOR_SCHEME		 p_scheme,
			const Core::Struct::IndexRangeList & p_ranges,
			const Renderer::ColorIndex			 p_colorIndex
		);
		void execute(
			const Entity					 p_ent,
			const Renderer::E_COLOR_SCHEME	 p_scheme,
			const Core::Struct::IndexRange & p_range,
			const Renderer::ColorIndex		 p_colorIndex
		);
		void execute(
			const Entity				   p_ent,
			const Renderer::E_COLOR_SCHEME p_scheme,
			const std::vector<Index> &	   p_values,
			const Renderer::ColorIndex	   p_colorIndex
		);
		void execute(
			const Entity				   p_ent,
			const Renderer::E_COLOR_SCHEME p_scheme,
			const Index					   p_value,
			const Renderer::ColorIndex	   p_colorIndex
		);

		void execute(
			const Entity						   p_ent,
			const Renderer::Color::PropertyColor & p_propertyColor,
			const Core::Struct::IndexRangeList &   p_ranges = {}
		);
		void execute(
			const Entity						   p_ent,
			const Renderer::Color::PropertyColor & p_propertyColor,
			const Core::Struct::IndexRange &	   p_range
		);
		void execute( const Entity p_ent, const Renderer::Color::PropertyColor & p_propertyColor, const Index p_value );
	};

	/**
	 * @brief Set item color scheme (no template).
	 */
	struct AddItem
	{
		void execute(
			const Entity						 p_ent,
			const Core::Struct::E_SYSTEM_ITEM	 p_item,
			const Renderer::E_COLOR_SCHEME		 p_scheme,
			const Core::Struct::IndexRangeList & p_ranges = {}
		);
		void execute(
			const Entity					  p_ent,
			const Core::Struct::E_SYSTEM_ITEM p_item,
			const Renderer::E_COLOR_SCHEME	  p_scheme,
			const Core::Struct::IndexRange &  p_range
		);
		void execute(
			const Entity					  p_ent,
			const Core::Struct::E_SYSTEM_ITEM p_item,
			const Renderer::E_COLOR_SCHEME	  p_scheme,
			const std::vector<Index> &		  p_values
		);
		void execute(
			const Entity					  p_ent,
			const Core::Struct::E_SYSTEM_ITEM p_item,
			const Renderer::E_COLOR_SCHEME	  p_scheme,
			const Index						  p_value
		);

		void execute(
			const Entity						 p_ent,
			const Core::Struct::E_SYSTEM_ITEM	 p_item,
			const Renderer::E_COLOR_SCHEME		 p_scheme,
			const Core::Struct::IndexRangeList & p_ranges,
			const Renderer::ColorIndex			 p_colorIndex
		);
		void execute(
			const Entity					  p_ent,
			const Core::Struct::E_SYSTEM_ITEM p_item,
			const Renderer::E_COLOR_SCHEME	  p_scheme,
			const Core::Struct::IndexRange &  p_range,
			const Renderer::ColorIndex		  p_colorIndex
		);
		void execute(
			const Entity					  p_ent,
			const Core::Struct::E_SYSTEM_ITEM p_item,
			const Renderer::E_COLOR_SCHEME	  p_scheme,
			const std::vector<Index> &		  p_values,
			const Renderer::ColorIndex		  p_colorIndex
		);
		void execute(
			const Entity					  p_ent,
			const Core::Struct::E_SYSTEM_ITEM p_item,
			const Renderer::E_COLOR_SCHEME	  p_scheme,
			const Index						  p_value,
			const Renderer::ColorIndex		  p_colorIndex
		);

		void execute(
			const Entity						   p_ent,
			const Core::Struct::E_SYSTEM_ITEM	   p_item,
			const Renderer::Color::PropertyColor & p_propertyColor,
			const Core::Struct::IndexRangeList &   p_ranges = {}
		);
		void execute(
			const Entity						   p_ent,
			const Core::Struct::E_SYSTEM_ITEM	   p_item,
			const Renderer::Color::PropertyColor & p_propertyColor,
			const Index							   p_value
		);
	};

	/**
	 * @brief Set item color scheme for selected items.
	 */
	struct AddSelected
	{
		void execute( const Renderer::E_COLOR_SCHEME p_scheme );
		void execute( const Renderer::E_COLOR_SCHEME p_scheme, const Renderer::ColorIndex p_colorIndex );
		void execute( const Renderer::Color::PropertyColor & p_propertyColor );
	};

	/**
	 * @brief Set secondary structure color scheme.
	 */
	template<Core::Struct::E_SYSTEM_ITEM ITEM>
	struct AddSecondaryStructure
	{
		void execute(
			const Entity									   p_ent,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRangeList &			   p_ranges = {}
		);
		void execute(
			const Entity									   p_ent,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRange &				   p_range
		);
		void execute(
			const Entity									   p_ent,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const std::vector<Index> &						   p_values
		);
		void execute(
			const Entity									   p_ent,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Index										   p_value
		);

		void execute(
			const Entity									   p_ent,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRangeList &			   p_ranges,
			const Renderer::ColorIndex						   p_colorIndex
		);
		void execute(
			const Entity									   p_ent,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRange &				   p_range,
			const Renderer::ColorIndex						   p_colorIndex
		);
		void execute(
			const Entity									   p_ent,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const std::vector<Index> &						   p_values,
			const Renderer::ColorIndex						   p_colorIndex
		);
		void execute(
			const Entity									   p_ent,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Index										   p_value,
			const Renderer::ColorIndex						   p_colorIndex
		);
	};

	/**
	 * @brief Set secondary structure color scheme (no template).
	 */
	struct AddSecondaryStructureItem
	{
		void execute(
			const Entity									   p_ent,
			const Core::Struct::E_SYSTEM_ITEM				   p_item,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRangeList &			   p_ranges = {}
		);
		void execute(
			const Entity									   p_ent,
			const Core::Struct::E_SYSTEM_ITEM				   p_item,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRange &				   p_range
		);
		void execute(
			const Entity									   p_ent,
			const Core::Struct::E_SYSTEM_ITEM				   p_item,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const std::vector<Index> &						   p_values
		);
		void execute(
			const Entity									   p_ent,
			const Core::Struct::E_SYSTEM_ITEM				   p_item,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Index										   p_value
		);

		void execute(
			const Entity									   p_ent,
			const Core::Struct::E_SYSTEM_ITEM				   p_item,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRangeList &			   p_ranges,
			const Renderer::ColorIndex						   p_colorIndex
		);
		void execute(
			const Entity									   p_ent,
			const Core::Struct::E_SYSTEM_ITEM				   p_item,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRange &				   p_range,
			const Renderer::ColorIndex						   p_colorIndex
		);
		void execute(
			const Entity									   p_ent,
			const Core::Struct::E_SYSTEM_ITEM				   p_item,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const std::vector<Index> &						   p_values,
			const Renderer::ColorIndex						   p_colorIndex
		);
		void execute(
			const Entity									   p_ent,
			const Core::Struct::E_SYSTEM_ITEM				   p_item,
			const Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Index										   p_value,
			const Renderer::ColorIndex						   p_colorIndex
		);
	};

} // namespace VTX::App::Action::Color
