#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/config/ssao.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/graph_builder.hpp"
#include <string_view>
#include <util/math.hpp>
#include <utility>

namespace VTX::Renderer::Builder::PostProcess
{
	struct SSAO
	{
		static constexpr std::string_view PASS = "SSAO";

		static Desc::Key programKey( const Config::E_SSAO_METHOD p_method )
		{
			switch ( p_method )
			{
			case Config::E_SSAO_METHOD::SSAO: return "SSAO.SSAO";
			case Config::E_SSAO_METHOD::SSAO_LINE: return "SSAO.Line";
			case Config::E_SSAO_METHOD::SAO: return "SSAO.SAO";
			case Config::E_SSAO_METHOD::BMGTAO: return "SSAO.BMGTAO";
			case Config::E_SSAO_METHOD::HBAO: return "SSAO.HBAO";
			case Config::E_SSAO_METHOD::COUNT: break;
			}

			return "SSAO.SSAO";
		}

		static Desc::Key build( GraphBuilder & p_graph, const Config::E_SSAO_METHOD p_method )
		{
			FilePath		shader		= "ssao/ssao.slang";
			const Desc::Key programName = programKey( p_method );
			switch ( p_method )
			{
			case Config::E_SSAO_METHOD::SSAO: shader = "ssao/ssao.slang"; break;
			case Config::E_SSAO_METHOD::SSAO_LINE: shader = "ssao/ssao_line.slang"; break;
			case Config::E_SSAO_METHOD::SAO: shader = "ssao/sao.slang"; break;
			case Config::E_SSAO_METHOD::BMGTAO: shader = "ssao/bmgtao.slang"; break;
			case Config::E_SSAO_METHOD::HBAO: shader = "ssao/hbao.slang"; break;
			case Config::E_SSAO_METHOD::COUNT: break;
			}

			auto pass = p_graph.pass( Desc::Key { PASS } )
							.in( "Geometry" )
							.as( "packedData" )
							.in( "Noise", "NearestRepeat" )
							.as( "noise" )
							.in( "Depth" )
							.as( "depth" );
			if ( p_method == Config::E_SSAO_METHOD::BMGTAO )
			{
				pass.in( "Color" ).as( "color" );
			}

			auto program
				= pass.out( Desc::Key { PASS } )
					  .program( programName )
					  .shader( shader )
					  .uniform( "intensity",
								Config::SSAO_INTENSITY_DEFAULT,
								std::pair { Config::SSAO_INTENSITY_MIN, Config::SSAO_INTENSITY_MAX } )
					  .uniform( "radius",
								Config::SSAO_RADIUS_DEFAULT,
								std::pair { Config::SSAO_RADIUS_MIN, Config::SSAO_RADIUS_MAX } )
					  .uniform( "scale",
								Config::SSAO_SCALE_DEFAULT,
								std::pair { Config::SSAO_SCALE_MIN, Config::SSAO_SCALE_MAX } );

			program.endProgram().endPass();

			return Desc::Key { PASS };
		}

		static void upload( Context::ContextWrapper & p_context, const Config::SSAO & p_config )
		{
			BinaryBuffer140 buffer;
			buffer.write( p_config.intensity );
			buffer.write( p_config.radius );
			buffer.write( p_config.scale );
			buffer.close();

			p_context.setBuffer( programKey( p_config.method ), buffer.bytes() );
		}
	};
} // namespace VTX::Renderer::Builder::PostProcess
