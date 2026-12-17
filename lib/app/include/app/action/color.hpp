#pragma once

#include "app/ecs.hpp"
#include "app/system/color.hpp"
#include <core/struct/topology.hpp>
#include <renderer/color.hpp>

namespace VTX::App::Action::Color
{
	/**
	 * @brief Set item color scheme.
	 */
	struct Add
	{
		void execute(
			const Entity						 p_ent,
			const Core::Struct::E_SYSTEM_ITEM	 p_item,
			const App::System::E_COLOR_SCHEME		 p_scheme,
			const Core::Struct::IndexRangeList & p_ranges = {}
		);
		void execute(
			const Entity						 p_ent,
			const Core::Struct::E_SYSTEM_ITEM	 p_item,
			const App::System::E_COLOR_SCHEME		 p_scheme,
			const Core::Struct::IndexRangeList & p_ranges,
			const Renderer::ColorIndex			 p_colorIndex
		);
		void execute(
			const Entity						   p_ent,
			const Core::Struct::E_SYSTEM_ITEM	   p_item,
			const App::System::PropertyColor & p_propertyColor,
			const Core::Struct::IndexRangeList &   p_ranges = {}
		);
	};

	/**
	 * @brief Set item color scheme for selected items.
	 */
	struct AddSelected
	{
		void execute( const App::System::E_COLOR_SCHEME p_scheme );
		void execute( const App::System::E_COLOR_SCHEME p_scheme, const Renderer::ColorIndex p_colorIndex );
		void execute( const App::System::PropertyColor & p_propertyColor );
	};

	/**
	 * @brief Set secondary structure color scheme.
	 */
	struct AddSecondaryStructure
	{
		void execute(
			const Entity									   p_ent,
			const Core::Struct::E_SYSTEM_ITEM				   p_item,
			const App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRangeList &			   p_ranges = {}
		);
		void execute(
			const Entity									   p_ent,
			const Core::Struct::E_SYSTEM_ITEM				   p_item,
			const App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE p_scheme,
			const Core::Struct::IndexRangeList &			   p_ranges,
			const Renderer::ColorIndex						   p_colorIndex
		);
	};

} // namespace VTX::App::Action::Color
