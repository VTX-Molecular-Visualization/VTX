#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/builder/transparency.hpp"
#include "renderer/config/outline.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/graph_builder.hpp"
#include <string_view>
#include <util/constants.hpp>
#include <util/math.hpp>
#include <utility>

namespace VTX::Renderer::Builder::PostProcess
{
	struct Outline
	{
		static constexpr std::string_view PASS = "Outline";

		static Desc::Key build( GraphBuilder & p_graph, const Desc::Key & p_input )
		{
			p_graph.pass( Desc::Key { PASS } )
				.in( p_input )
				.as( "color" )
				.in( "Depth" )
				.as( "depth" )
				.in( Desc::Key { Transparency::FRONT_DISTANCE } )
				.as( "frontDepth" )
				.out( Desc::Key { PASS } )
				.program( Desc::Key { PASS } )
				.shader( "outline.slang" )
				.uniform( "color", COLOR_WHITE.toLinear() )
				.uniform(
					"sensitivity",
					Config::OUTLINE_SENSITIVITY_DEFAULT,
					std::pair { Config::OUTLINE_SENSITIVITY_MIN, Config::OUTLINE_SENSITIVITY_MAX }
				)
				.uniform(
					"thickness",
					Config::OUTLINE_THICKNESS_DEFAULT,
					std::pair { Config::OUTLINE_THICKNESS_MIN, Config::OUTLINE_THICKNESS_MAX }
				)
				.endProgram()
				.endPass();

			return Desc::Key { PASS };
		}

		static void upload( Context::ContextWrapper & p_context, const Config::Outline & p_config )
		{
			BinaryBuffer140 buffer;
			buffer.write( p_config.color.toLinear() );
			buffer.write( p_config.sensitivity );
			buffer.write( p_config.thickness );
			buffer.close();

			p_context.setBuffer( Desc::Key { PASS }, buffer.bytes() );
		}
	};
} // namespace VTX::Renderer::Builder::PostProcess
