#pragma once

#include "app/ecs.hpp"
#include "app/preset/color_layout.hpp"
#include <util/color/rgba.hpp>

namespace VTX::App::Action::ColorLayout
{

	/**
	 * @brief Change a single color.
	 */
	struct Change
	{
		void execute( Entity, Index, const Util::Color::Rgba & );
	};

	/**
	 * @brief Change all colors.
	 */
	struct ChangeAll
	{
		void execute( Entity, const App::Preset::ColorLayoutArray & );
	};

	/**
	 * @brief Randomize all colors.
	 */
	struct Randomize
	{
		void execute( Entity );
	};

} // namespace VTX::App::Action::ColorLayout
