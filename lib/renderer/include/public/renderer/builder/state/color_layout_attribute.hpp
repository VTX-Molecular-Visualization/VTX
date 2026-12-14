#pragma once

#include "renderer/caches.hpp"
#include "renderer/color.hpp"
#include <vector>

namespace VTX::Renderer::Builder::State
{
	struct ColorLayoutAttribute
	{
		static std::vector<Color::LayoutArray> buildLinearPages( const Cache::ColorLayout & p_colorLayout );
	};
} // namespace VTX::Renderer::Builder::State
