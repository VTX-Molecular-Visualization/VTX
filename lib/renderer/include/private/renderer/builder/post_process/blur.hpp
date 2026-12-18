#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/builder/post_process/ssao.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/graph_builder.hpp"
#include <string_view>
#include <utility>

namespace VTX::Renderer::Builder::PostProcess
{
	struct BlurX
	{
		static constexpr std::string_view PASS = "BlurX";

		static Desc::Key build( GraphBuilder & p_graph, const Desc::Key & p_input )
		{
			p_graph.pass( Desc::Key { PASS } )
				.in( p_input )
				.as( "color" )
				.in( "Depth" )
				.as( "depth" )
				.out( Desc::Key { PASS } )
				.program( Desc::Key { PASS } )
				.shader( "blur.slang" )
				.uniform( "direction", Vec2i( 1, 0 ) )
				.uniform(
					"size", Config::BLUR_SIZE_DEFAULT, std::pair { Config::BLUR_SIZE_MIN, Config::BLUR_SIZE_MAX } )
				.uniform(
					"scale", Config::SSAO_SCALE_DEFAULT, std::pair { Config::SSAO_SCALE_MIN, Config::SSAO_SCALE_MAX } )
				.endProgram()
				.endPass();

			return Desc::Key { PASS };
		}

		static void upload( Context::ContextWrapper & p_context, const Config::SSAO & p_config )
		{
			BinaryBuffer140 buffer;
			buffer.write( Vec2i( 1, 0 ) );
			buffer.write( p_config.blurSize );
			buffer.write( p_config.scale );
			buffer.close();

			p_context.setBuffer( Desc::Key { PASS }, buffer.bytes() );
		}
	};

	struct BlurY
	{
		static constexpr std::string_view PASS = "BlurY";

		static Desc::Key build( GraphBuilder & p_graph, const Desc::Key & p_input )
		{
			p_graph.pass( Desc::Key { PASS } )
				.in( p_input )
				.as( "color" )
				.in( "Depth" )
				.as( "depth" )
				.out( Desc::Key { PASS } )
				.program( Desc::Key { PASS } )
				.shader( "blur.slang" )
				.uniform( "direction", Vec2i( 0, 1 ) )
				.uniform(
					"size", Config::BLUR_SIZE_DEFAULT, std::pair { Config::BLUR_SIZE_MIN, Config::BLUR_SIZE_MAX } )
				.uniform(
					"scale", Config::SSAO_SCALE_DEFAULT, std::pair { Config::SSAO_SCALE_MIN, Config::SSAO_SCALE_MAX } )
				.endProgram()
				.endPass();

			return Desc::Key { PASS };
		}

		static void upload( Context::ContextWrapper & p_context, const Config::SSAO & p_config )
		{
			BinaryBuffer140 buffer;
			buffer.write( Vec2i( 0, 1 ) );
			buffer.write( p_config.blurSize );
			buffer.write( p_config.scale );
			buffer.close();

			p_context.setBuffer( Desc::Key { PASS }, buffer.bytes() );
		}
	};
} // namespace VTX::Renderer::Builder::PostProcess
