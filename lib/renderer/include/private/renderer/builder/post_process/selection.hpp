#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/builder/transparency.hpp"
#include "renderer/config/selection.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/graph_builder.hpp"
#include <string_view>
#include <util/constants.hpp>

namespace VTX::Renderer::Builder::PostProcess
{
	struct Selection
	{
		static constexpr std::string_view PASS = "Selection";

		static Desc::Key build( GraphBuilder & p_graph, const Desc::Key & p_input )
		{
			p_graph.pass( Desc::Key { PASS } )
				.in( "Geometry" )
				.as( "packedData" )
				.in( p_input )
				.as( "color" )
				.in( "Depth" )
				.as( "depth" )
				.in( Desc::Key { Transparency::SELECTION } )
				.as( "transparentSelection" )
				.out( Desc::Key { PASS } )
				.program( Desc::Key { PASS } )
				.shader( "selection.slang" )
				.uniform( "color", Config::COLOR_SELECTION_DEFAULT.toLinear() )
				.endProgram()
				.endPass();

			return Desc::Key { PASS };
		}

		static void upload( Context::ContextWrapper & p_context, const Config::Selection & p_config )
		{
			BinaryBuffer140 buffer;
			buffer.write( p_config.color.toLinear() );
			buffer.close();

			p_context.setBuffer( Desc::Key { PASS }, buffer.bytes() );
		}
	};
} // namespace VTX::Renderer::Builder::PostProcess
