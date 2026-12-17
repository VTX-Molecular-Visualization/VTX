#pragma once

#include "renderer/cache/palette.hpp"
#include "renderer/color.hpp"
#include <vector>

namespace VTX::Renderer::Builder::State
{
	struct PaletteAttribute
	{
		static std::vector<Color::Page> buildLinearPages( const Cache::Palette & p_palette );
	};
} // namespace VTX::Renderer::Builder::State
