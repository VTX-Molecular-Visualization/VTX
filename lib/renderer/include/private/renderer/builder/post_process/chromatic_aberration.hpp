#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/config/chromatic_aberration.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/graph_builder.hpp"
#include <string_view>
#include <util/math.hpp>
#include <utility>

namespace VTX::Renderer::Builder::PostProcess
{
	struct ChromaticAberration
	{
		static constexpr std::string_view PASS = "ChromaticAberration";

		static Desc::Key build( GraphBuilder & p_graph, const Desc::Key & p_input )
		{
			p_graph.pass( Desc::Key { PASS } )
				.in( p_input )
				.as( "color" )
				.out( Desc::Key { PASS } )
				.program( Desc::Key { PASS } )
				.shader( "chromatic_aberration.slang" )
				.uniform( "offsetRed",
						  Config::CHROMAB_RED_DEFAULT,
						  std::pair { Config::CHROMAB_RGB_MIN, Config::CHROMAB_RGB_MAX } )
				.uniform( "offsetGreen",
						  Config::CHROMAB_GREEN_DEFAULT,
						  std::pair { Config::CHROMAB_RGB_MIN, Config::CHROMAB_RGB_MAX } )
				.uniform( "offsetBlue",
						  Config::CHROMAB_BLUE_DEFAULT,
						  std::pair { Config::CHROMAB_RGB_MIN, Config::CHROMAB_RGB_MAX } )
				.endProgram()
				.endPass();

			return Desc::Key { PASS };
		}

		static void upload( Context::ContextWrapper & p_context, const Config::ChromaticAberration & p_config )
		{
			BinaryBuffer140 buffer;
			buffer.write( p_config.red );
			buffer.write( p_config.green );
			buffer.write( p_config.blue );
			buffer.close();

			p_context.setBuffer( Desc::Key { PASS }, buffer.bytes() );
		}
	};
} // namespace VTX::Renderer::Builder::PostProcess
