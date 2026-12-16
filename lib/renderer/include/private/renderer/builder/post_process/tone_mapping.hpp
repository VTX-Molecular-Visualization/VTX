#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/config/tone_mapping.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/graph_builder.hpp"
#include <cstdint>
#include <string_view>
#include <util/math.hpp>
#include <utility>

namespace VTX::Renderer::Builder::PostProcess
{
	struct ToneMapping
	{
		static constexpr std::string_view PASS = "ToneMapping";

		static Desc::Key build( GraphBuilder & p_graph, const Desc::Key & p_input )
		{
			p_graph.pass( Desc::Key { PASS } )
				.in( p_input )
				.as( "color" )
				.out( Desc::Key { PASS } )
				.program( Desc::Key { PASS } )
				.shader( "tone_mapping.slang" )
				.uniform( "mode",
						  static_cast<uint32_t>( Config::TONE_MAPPING_MODE_DEFAULT ),
						  std::pair { 0u, static_cast<uint32_t>( Config::E_TONE_MAPPING::COUNT ) - 1u } )
				.uniform( "exposure",
						  Config::TONE_MAPPING_EXPOSURE_DEFAULT,
						  std::pair { Config::TONE_MAPPING_EXPOSURE_MIN, Config::TONE_MAPPING_EXPOSURE_MAX } )
				.endProgram()
				.endPass();

			return Desc::Key { PASS };
		}

		static void upload( Context::ContextWrapper & p_context, const Config::ToneMapping & p_config )
		{
			BinaryBuffer140 buffer;
			buffer.write( static_cast<uint32_t>( p_config.mode ) );
			buffer.write( p_config.exposure );
			buffer.close();

			p_context.setBuffer( Desc::Key { PASS }, buffer.bytes() );
		}
	};
} // namespace VTX::Renderer::Builder::PostProcess
