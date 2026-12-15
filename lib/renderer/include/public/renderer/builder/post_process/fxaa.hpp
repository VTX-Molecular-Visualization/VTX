#pragma once

#include "renderer/descriptors.hpp"
#include "renderer/graph_builder.hpp"
#include <string_view>

namespace VTX::Renderer::Builder::PostProcess
{
	struct FXAA
	{
		static constexpr std::string_view PASS = "FXAA";

		static Desc::Key build( GraphBuilder & p_graph, const Desc::Key & p_input )
		{
			p_graph.pass( Desc::Key { PASS } )
				.in( p_input )
				.as( "color" )
				.out( Desc::Key { PASS } )
				.program( Desc::Key { PASS } )
				.shaders( { "fxaa.slang" } )
				.endProgram()
				.endPass();

			return Desc::Key { PASS };
		}
	};
} // namespace VTX::Renderer::Builder::PostProcess
