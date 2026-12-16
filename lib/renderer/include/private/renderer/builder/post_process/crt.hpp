#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/config/crt.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/graph_builder.hpp"
#include <string_view>
#include <util/math.hpp>
#include <utility>

namespace VTX::Renderer::Builder::PostProcess
{
	struct CRT
	{
		static constexpr std::string_view PASS = "CRT";

		static Desc::Key build( GraphBuilder & p_graph, const Desc::Key & p_input )
		{
			p_graph.pass( Desc::Key { PASS } )
				.in( p_input )
				.as( "color" )
				.out( Desc::Key { PASS } )
				.program( Desc::Key { PASS } )
				.shader( "crt.slang" )
				.uniform( "curvature", Vec2f( Config::CRT_CURVATURE_X_DEFAULT, Config::CRT_CURVATURE_Y_DEFAULT ) )
				.uniform(
					"ratio", Config::CRT_RATIO_DEFAULT, std::pair { Config::CRT_RATIO_MIN, Config::CRT_RATIO_MAX } )
				.uniform( "opacityX",
						  Config::CRT_GRANINESS_X_DEFAULT,
						  std::pair { Config::CRT_GRANINESS_MIN, Config::CRT_GRANINESS_MAX } )
				.uniform( "opacityY",
						  Config::CRT_GRANINESS_Y_DEFAULT,
						  std::pair { Config::CRT_GRANINESS_MIN, Config::CRT_GRANINESS_MAX } )
				.uniform( "roundness",
						  Config::CRT_VIGNETTE_ROUNDNESS_DEFAULT,
						  std::pair { Config::CRT_VIGNETTE_ROUNDNESS_MIN, Config::CRT_VIGNETTE_ROUNDNESS_MAX } )
				.uniform( "opacityVignette",
						  Config::CRT_VIGNETTE_INTENSITY_DEFAULT,
						  std::pair { Config::CRT_VIGNETTE_INTENSITY_MIN, Config::CRT_VIGNETTE_INTENSITY_MAX } )
				.uniform( "brightness",
						  Config::CRT_BRIGHTNESS_DEFAULT,
						  std::pair { Config::CRT_BRIGHTNESS_MIN, Config::CRT_BRIGHTNESS_MAX } )
				.endProgram()
				.endPass();

			return Desc::Key { PASS };
		}

		static void upload( Context::ContextWrapper & p_context, const Config::CRT & p_config )
		{
			BinaryBuffer140 buffer;
			buffer.write( Vec2f( p_config.curvatureX, p_config.curvatureY ) );
			buffer.write( p_config.ratio );
			buffer.write( p_config.graninessX );
			buffer.write( p_config.graninessY );
			buffer.write( p_config.vignetteRoundness );
			buffer.write( p_config.vignetteIntensity );
			buffer.write( p_config.brightness );
			buffer.close();

			p_context.setBuffer( Desc::Key { PASS }, buffer.bytes() );
		}
	};
} // namespace VTX::Renderer::Builder::PostProcess
