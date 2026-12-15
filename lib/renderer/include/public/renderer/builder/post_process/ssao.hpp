#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/graph_builder.hpp"
#include <string_view>
#include <util/math.hpp>
#include <utility>

namespace VTX::Renderer
{
	constexpr bool	ACTIVE_SSAO_DEFAULT	   = true;
	constexpr float SSAO_INTENSITY_DEFAULT = 5.f;
	constexpr float SSAO_INTENSITY_MIN	   = 1.f;
	constexpr float SSAO_INTENSITY_MAX	   = 20.f;
	constexpr float SSAO_RADIUS_DEFAULT	   = 0.5f;
	constexpr float SSAO_RADIUS_MIN		   = 0.1f;
	constexpr float SSAO_RADIUS_MAX		   = 20.f;
	constexpr float SSAO_SCALE_DEFAULT	   = 2.f;
	constexpr float SSAO_SCALE_MIN		   = 0.25f;
	constexpr float SSAO_SCALE_MAX		   = 4.f;
	constexpr float BLUR_SIZE_DEFAULT	   = 17.f;
	constexpr float BLUR_SIZE_MIN		   = 1.f;
	constexpr float BLUR_SIZE_MAX		   = 99.f;

	enum struct E_SSAO_METHOD : uint8_t
	{
		SSAO,
		SSAO_LINE,
		SAO,
		BMGTAO,
		HBAO,
		COUNT
	};

	constexpr E_SSAO_METHOD SSAO_METHOD_DEFAULT = E_SSAO_METHOD::SSAO;

	struct SSAOConfig
	{
		E_SSAO_METHOD method = SSAO_METHOD_DEFAULT;
		float		  intensity = SSAO_INTENSITY_DEFAULT;
		float		  radius = SSAO_RADIUS_DEFAULT;
		float		  scale = SSAO_SCALE_DEFAULT;
		float		  blurSize = BLUR_SIZE_DEFAULT;

		void clamp()
		{
			intensity = Util::Math::clamp( intensity, SSAO_INTENSITY_MIN, SSAO_INTENSITY_MAX );
			radius	  = Util::Math::clamp( radius, SSAO_RADIUS_MIN, SSAO_RADIUS_MAX );
			scale	  = Util::Math::clamp( scale, SSAO_SCALE_MIN, SSAO_SCALE_MAX );
			blurSize  = Util::Math::clamp( blurSize, BLUR_SIZE_MIN, BLUR_SIZE_MAX );
		}
	};
} // namespace VTX::Renderer

namespace VTX::Renderer::Builder::PostProcess
{
	struct SSAO
	{
		static constexpr std::string_view PASS = "SSAO";

		static Desc::Key programKey( const E_SSAO_METHOD p_method )
		{
			switch ( p_method )
			{
			case E_SSAO_METHOD::SSAO: return "SSAO.SSAO";
			case E_SSAO_METHOD::SSAO_LINE: return "SSAO.Line";
			case E_SSAO_METHOD::SAO: return "SSAO.SAO";
			case E_SSAO_METHOD::BMGTAO: return "SSAO.BMGTAO";
			case E_SSAO_METHOD::HBAO: return "SSAO.HBAO";
			case E_SSAO_METHOD::COUNT: break;
			}

			return "SSAO.SSAO";
		}

		static Desc::Key build( GraphBuilder & p_graph, const E_SSAO_METHOD p_method )
		{
			FilePath		shader		= "ssao/ssao.slang";
			const Desc::Key programName = programKey( p_method );
			switch ( p_method )
			{
			case E_SSAO_METHOD::SSAO: shader = "ssao/ssao.slang"; break;
			case E_SSAO_METHOD::SSAO_LINE: shader = "ssao/ssao_line.slang"; break;
			case E_SSAO_METHOD::SAO: shader = "ssao/sao.slang"; break;
			case E_SSAO_METHOD::BMGTAO: shader = "ssao/bmgtao.slang"; break;
			case E_SSAO_METHOD::HBAO: shader = "ssao/hbao.slang"; break;
			case E_SSAO_METHOD::COUNT: break;
			}

			auto pass = p_graph.pass( Desc::Key { PASS } )
							.in( "Geometry" )
							.as( "packedData" )
							.in( "Noise", "NearestRepeat" )
							.as( "noise" )
							.in( "Depth" )
							.as( "depth" );
			if ( p_method == E_SSAO_METHOD::BMGTAO )
			{
				pass.in( "Color" ).as( "color" );
			}

			auto program
				= pass.out( Desc::Key { PASS } )
					  .program( programName )
					  .shaders( { shader } )
					  .uniform(
						  "intensity", SSAO_INTENSITY_DEFAULT, std::pair { SSAO_INTENSITY_MIN, SSAO_INTENSITY_MAX } )
					  .uniform( "radius", SSAO_RADIUS_DEFAULT, std::pair { SSAO_RADIUS_MIN, SSAO_RADIUS_MAX } )
					  .uniform( "scale", SSAO_SCALE_DEFAULT, std::pair { SSAO_SCALE_MIN, SSAO_SCALE_MAX } );

			program.endProgram().endPass();

			return Desc::Key { PASS };
		}

		static void upload( Context::ContextWrapper & p_context, const SSAOConfig & p_config )
		{
			BinaryBuffer140 buffer;
			buffer.write( p_config.intensity );
			buffer.write( p_config.radius );
			buffer.write( p_config.scale );
			buffer.close();

			p_context.setBuffer( { programKey( p_config.method ) }, buffer.bytes() );
		}
	};
} // namespace VTX::Renderer::Builder::PostProcess
