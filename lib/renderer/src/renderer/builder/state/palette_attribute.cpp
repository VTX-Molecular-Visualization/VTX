#include "renderer/builder/state/palette_attribute.hpp"

namespace VTX::Renderer::Builder::State
{
	std::vector<Color::Page> PaletteAttribute::buildLinearPages( const Cache::Palette & p_palette )
	{
		std::vector<Color::Page> pages = p_palette.pages;
		for ( Color::Page & page : pages )
		{
			for ( Util::Color::Rgba & color : page )
			{
				color = color.toLinear();
			}
		}

		return pages;
	}
} // namespace VTX::Renderer::Builder::State
