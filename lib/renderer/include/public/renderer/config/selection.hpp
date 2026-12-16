#pragma once

#include <util/constants.hpp>

namespace VTX::Renderer::Config
{
	constexpr bool					   ACTIVE_SELECTION_DEFAULT = true;
	static constexpr Util::Color::Rgba COLOR_SELECTION_DEFAULT	= Util::Color::Rgba( 45, 243, 26 );

	struct Selection
	{
		Util::Color::Rgba color = COLOR_SELECTION_DEFAULT;
	};
} // namespace VTX::Renderer::Config
