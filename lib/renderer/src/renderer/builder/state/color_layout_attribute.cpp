#include "renderer/builder/state/color_layout_attribute.hpp"

namespace VTX::Renderer::Builder::State
{
	namespace
	{
		Color::LayoutArray _toLinear( const Color::Layout & p_page )
		{
			Color::LayoutArray linearColors = p_page.colors;
			for ( Util::Color::Rgba & color : linearColors )
			{
				color = color.toLinear();
			}

			return linearColors;
		}
	} // namespace

	std::vector<Color::LayoutArray> ColorLayoutAttribute::buildLinearPages( const Cache::ColorLayout & p_colorLayout )
	{
		std::vector<Color::LayoutArray> pages;
		pages.reserve( 1 + Color::GRADIENT_COUNT );

		pages.emplace_back( _toLinear( p_colorLayout.data ) );
		for ( const Color::Layout & gradient : p_colorLayout.gradients )
		{
			pages.emplace_back( _toLinear( gradient ) );
		}

		return pages;
	}
} // namespace VTX::Renderer::Builder::State
