#include "renderer/color.hpp"
#include <algorithm>

namespace VTX::Renderer::Color
{
	std::span<const Util::Color::Rgba> getGradientControlPoints( const E_GRADIENT p_gradient )
	{
		using Util::Color::Rgba;

		static constexpr std::array VIRIDIS { Rgba( 68, 1, 84 ),	Rgba( 72, 37, 118 ),  Rgba( 65, 68, 135 ),
											  Rgba( 53, 96, 141 ),	Rgba( 42, 120, 142 ), Rgba( 33, 144, 140 ),
											  Rgba( 34, 168, 132 ), Rgba( 67, 191, 113 ), Rgba( 122, 209, 81 ),
											  Rgba( 187, 223, 39 ), Rgba( 253, 231, 37 ) };
		static constexpr std::array PLASMA { Rgba( 13, 8, 135 ),   Rgba( 65, 4, 157 ),	 Rgba( 106, 0, 168 ),
											 Rgba( 143, 13, 164 ), Rgba( 177, 42, 144 ), Rgba( 204, 70, 120 ),
											 Rgba( 225, 100, 98 ), Rgba( 242, 132, 75 ), Rgba( 252, 166, 54 ),
											 Rgba( 252, 206, 37 ), Rgba( 240, 249, 33 ) };
		static constexpr std::array INFERNO { Rgba( 0, 0, 4 ),		Rgba( 22, 11, 57 ),	  Rgba( 66, 10, 104 ),
											  Rgba( 106, 23, 110 ), Rgba( 147, 38, 103 ), Rgba( 188, 55, 84 ),
											  Rgba( 221, 81, 58 ),	Rgba( 243, 120, 25 ), Rgba( 252, 165, 10 ),
											  Rgba( 246, 215, 70 ), Rgba( 252, 255, 164 ) };
		static constexpr std::array COOLWARM { Rgba( 59, 76, 192 ), Rgba( 221, 221, 221 ), Rgba( 180, 4, 38 ) };
		static constexpr std::array GREYSCALE { Rgba( 0, 0, 0 ), Rgba( 255, 255, 255 ) };

		switch ( p_gradient )
		{
		case E_GRADIENT::VIRIDIS: return VIRIDIS;
		case E_GRADIENT::PLASMA: return PLASMA;
		case E_GRADIENT::INFERNO: return INFERNO;
		case E_GRADIENT::COOLWARM: return COOLWARM;
		case E_GRADIENT::GREYSCALE: return GREYSCALE;
		default: assert( false && "Unhandled gradient." ); return GREYSCALE;
		}
	}

	Layout makeGradientLayout( const E_GRADIENT p_gradient )
	{
		const std::span<const Util::Color::Rgba> points = getGradientControlPoints( p_gradient );
		assert( points.size() >= 2 );

		std::vector<Vec3f> labs;
		labs.reserve( points.size() );
		for ( const Util::Color::Rgba & point : points )
		{
			labs.push_back( point.toOklab() );
		}

		const size_t segments = points.size() - 1;
		Layout		 layout;
		for ( size_t i = 0; i < COLOR_LAYOUT_SIZE; ++i )
		{
			const float	 t		 = static_cast<float>( i * segments ) / static_cast<float>( COLOR_LAYOUT_SIZE - 1 );
			const size_t segment = std::min( static_cast<size_t>( t ), segments - 1 );
			const float	 factor	 = t - static_cast<float>( segment );

			layout.colors[ i ]
				= Util::Color::Rgba::fromOklab( labs[ segment ] + ( labs[ segment + 1 ] - labs[ segment ] ) * factor );
		}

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
