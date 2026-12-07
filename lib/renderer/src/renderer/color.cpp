#include "renderer/color.hpp"
#include <algorithm>
#include <cassert>

namespace VTX::Renderer::Color
{
	Layout makeGradientLayout( const E_GRADIENT p_gradient )
	{
		const std::span<const Util::Color::Rgba> colors = getGradientColors( p_gradient );
		assert( colors.size() == COLOR_LAYOUT_SIZE );

		Layout layout;
		std::copy( colors.begin(), colors.end(), layout.colors.begin() );

		return layout;
	}

	GradientLayoutArray makeGradientLayouts()
	{
		GradientLayoutArray layouts;
		for ( size_t i = 0; i < GRADIENT_COUNT; ++i )
		{
			layouts[ i ] = makeGradientLayout( static_cast<E_GRADIENT>( i ) );
		}
		return layouts;
	}

	Layout toHighContrast( const Layout & p_source )
	{
		Layout result = p_source;
		for ( Util::Color::Rgba & color : result.colors )
		{
			color = color.toHighContrast();
		}
		return result;
	}

	Layout toColorblind( const Layout & p_source )
	{
		Layout result = p_source;
		for ( Util::Color::Rgba & color : result.colors )
		{
			color = color.toColorblind();
		}
		return result;
	}
} // namespace VTX::Renderer::Color
