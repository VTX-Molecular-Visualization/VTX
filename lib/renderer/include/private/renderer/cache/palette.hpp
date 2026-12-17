#pragma once

#include "renderer/color.hpp"
#include <vector>

namespace VTX::Renderer::Cache
{
	struct Palette
	{
		std::vector<Color::Page> pages;
	};
} // namespace VTX::Renderer::Cache
