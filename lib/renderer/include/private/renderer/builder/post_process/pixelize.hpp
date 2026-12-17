#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/config/pixelize.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/graph_builder.hpp"
#include <string_view>
#include <util/math.hpp>
#include <util/types.hpp>
#include <utility>

namespace VTX::Renderer::Builder::PostProcess
{
	struct Pixelize
	{
		static constexpr std::string_view PASS = "Pixelize";

		static Desc::Key build( GraphBuilder & p_graph, const Desc::Key & p_input )
		{
			p_graph.pass( Desc::Key { PASS } )
				.in( "Geometry" )
				.as( "packedData" )
				.in( p_input )
				.as( "color" )
				.out( Desc::Key { PASS } )
				.program( Desc::Key { PASS } )
				.shader( "pixelize.slang" )
				.uniform( "size",
						  Config::PIXELIZE_SIZE_DEFAULT,
						  std::pair { static_cast<double>( Config::PIXELIZE_SIZE_MIN ),
									  static_cast<double>( Config::PIXELIZE_SIZE_MAX ) } )
				.uniform( "background", static_cast<unsigned int>( Config::PIXELIZE_BACKGROUND_DEFAULT ) )
				.endProgram()
				.endPass();

			return Desc::Key { PASS };
		}

		static void upload( Context::ContextWrapper & p_context, const Config::Pixelize & p_config )
		{
			BinaryBuffer140 buffer;
			buffer.write( p_config.size );
			buffer.write( static_cast<uint32_t>( p_config.background ) );
			buffer.close();

			p_context.setBuffer( Desc::Key { PASS }, buffer.bytes() );
		}
	};
} // namespace VTX::Renderer::Builder::PostProcess
