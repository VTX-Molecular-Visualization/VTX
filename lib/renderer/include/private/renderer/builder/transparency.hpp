#pragma once

#include "renderer/builder/post_process/shading.hpp"
#include "renderer/builder/primitive.hpp"
#include "renderer/cache/transparency.hpp"
#include "renderer/graph_builder.hpp"
#include <cstddef>
#include <string_view>
#include <util/constants.hpp>
#include <vector>

namespace VTX::Renderer::Builder
{
	struct Transparency
	{
		static constexpr std::string_view FRONT_PASS	 = "TransparencyFront";
		static constexpr std::string_view FRONT_DISTANCE = "TransparencyFrontDistance";
		static constexpr std::string_view FRONT_PICKING	 = "TransparencyFrontPicking";
		static constexpr std::string_view FRONT_DEPTH	 = "TransparencyFrontDepth";
		static constexpr std::string_view PASS			 = "Transparency";
		static constexpr std::string_view FRONT			 = "TransparencyFrontColor";
		static constexpr std::string_view ACCUMULATION	 = "TransparencyAccumulation";
		static constexpr std::string_view ABSORBANCE	 = "TransparencyAbsorbance";
		static constexpr std::string_view SELECTION		 = "TransparencySelection";
		static constexpr std::string_view COMPOSITE		 = "TransparencyComposite";

		static Desc::Key build(
			GraphBuilder &				p_graph,
			const Desc::Key &			p_input,
			const Cache::Transparency & p_transparency,
			const Config::E_SHADING		p_mode
		)
		{
			using namespace Desc;

			p_graph.texture( Key { FRONT_DISTANCE }, E_FORMAT::R32F )
				.texture( Key { FRONT_PICKING }, E_FORMAT::RG32UI )
				.texture( Key { FRONT_DEPTH }, E_FORMAT::DEPTH_COMPONENT32F )
				.texture( Key { FRONT }, E_FORMAT::RGBA16F )
				.texture( Key { ACCUMULATION }, E_FORMAT::RGBA16F )
				.texture( Key { ABSORBANCE }, E_FORMAT::R16F )
				.texture( Key { SELECTION }, E_FORMAT::R16F )
				.texture( Key { COMPOSITE }, E_FORMAT::RGBA16F );

			PassBuilder frontPass = p_graph.pass( Key { FRONT_PASS } );
			frontPass.settings( { E_SETTING::CLEAR_COLOR, E_SETTING::CLEAR_DEPTH, E_SETTING::ENABLE_DEPTH } )
				.clearColor( VEC4F_ZERO )
				.in( "Depth" )
				.as( "depth" )
				.out( Key { FRONT_DISTANCE } )
				.out( Key { FRONT_PICKING } )
				.out( Key { FRONT_DEPTH } );
			_addPrimitives( frontPass, FRONT_PASS, "fragmentFront", p_transparency );
			frontPass.endPass();

			PassBuilder transparentPass = p_graph.pass( Key { PASS } );
			transparentPass.settings( { E_SETTING::CLEAR_COLOR } )
				.clearColor( VEC4F_ZERO )
				.in( "Depth" )
				.as( "depth" )
				.in( Key { FRONT_DISTANCE } )
				.as( "frontDepth" );
			PostProcess::Shading::addMaterialInputs( transparentPass );
			transparentPass.out( Key { FRONT } )
				.blend( E_BLEND::ADDITIVE )
				.out( Key { ACCUMULATION } )
				.blend( E_BLEND::ADDITIVE )
				.out( Key { ABSORBANCE } )
				.blend( E_BLEND::ADDITIVE )
				.out( Key { SELECTION } )
				.blend( E_BLEND::MAX );
			const Key modeName = PostProcess::Shading::modeName( p_mode );
			_addPrimitives(
				transparentPass, Key { PASS } + "." + modeName, "fragmentTransparent" + modeName, p_transparency
			);
			transparentPass.endPass();

			p_graph.pass( Key { COMPOSITE } )
				.in( p_input )
				.as( "color" )
				.in( Key { FRONT } )
				.as( "front" )
				.in( Key { ACCUMULATION } )
				.as( "accumulation" )
				.in( Key { ABSORBANCE } )
				.as( "absorbance" )
				.out( Key { COMPOSITE } )
				.program( Key { COMPOSITE } )
				.shader( "transparency_composite.slang" )
				.endProgram()
				.endPass();

			return Key { COMPOSITE };
		}

		static void buildPlaceholders( GraphBuilder & p_graph )
		{
			using namespace Desc;

			p_graph
				.texture( Key { FRONT_DISTANCE }, E_FORMAT::R32F, std::vector<std::byte>( 4 ), Size2DAbsolute { 1, 1 } )
				.texture( Key { SELECTION }, E_FORMAT::R16F, std::vector<std::byte>( 2 ), Size2DAbsolute { 1, 1 } );
		}

	  private:
		static void _addPrimitives(
			PassBuilder &				p_pass,
			const std::string_view		p_prefix,
			const std::string_view		p_fragmentEntryPoint,
			const Cache::Transparency & p_transparency
		)
		{
			for ( const Primitive & primitive : PRIMITIVES )
			{
				if ( primitive.isIn( p_transparency ) )
				{
					primitive.addTo(
						p_pass,
						Desc::Key { p_prefix } + "." + Desc::Key { primitive.name },
						"vertexTransparent",
						p_fragmentEntryPoint
					);
				}
			}
		}
	};
} // namespace VTX::Renderer::Builder
