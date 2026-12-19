#pragma once

#include "renderer/geometry/cylinder.hpp"
#include "renderer/geometry/ribbon.hpp"
#include "renderer/geometry/ses.hpp"
#include "renderer/geometry/sphere.hpp"
#include "renderer/graph_builder.hpp"
#include <array>
#include <string_view>
#include <util/constants.hpp>

namespace VTX::Renderer::Builder
{
	struct Transparency
	{
		static constexpr std::string_view FRONT_PASS	 = "TransparencyFront";
		static constexpr std::string_view FRONT_DISTANCE = "TransparencyFrontDistance";
		static constexpr std::string_view FRONT_DEPTH	 = "TransparencyFrontDepth";
		static constexpr std::string_view PASS			 = "Transparency";
		static constexpr std::string_view FRONT			 = "TransparencyFrontColor";
		static constexpr std::string_view ACCUMULATION	 = "TransparencyAccumulation";
		static constexpr std::string_view ABSORBANCE	 = "TransparencyAbsorbance";
		static constexpr std::string_view COMPOSITE		 = "TransparencyComposite";

		static Desc::Key build( GraphBuilder & p_graph, const Desc::Key & p_input )
		{
			using namespace Desc;

			p_graph.texture( Key { FRONT_DISTANCE }, E_FORMAT::R32F )
				.texture( Key { FRONT_DEPTH }, E_FORMAT::DEPTH_COMPONENT32F )
				.texture( Key { FRONT }, E_FORMAT::RGBA16F )
				.texture( Key { ACCUMULATION }, E_FORMAT::RGBA16F )
				.texture( Key { ABSORBANCE }, E_FORMAT::R16F )
				.texture( Key { COMPOSITE }, E_FORMAT::RGBA16F );

			PassBuilder frontPass = p_graph.pass( Key { FRONT_PASS } );
			frontPass.settings( { E_SETTING::CLEAR_COLOR, E_SETTING::CLEAR_DEPTH, E_SETTING::ENABLE_DEPTH } )
				.clearColor( VEC4F_ZERO )
				.in( "Depth" )
				.as( "depth" )
				.out( Key { FRONT_DISTANCE } )
				.out( Key { FRONT_DEPTH } );
			_addPrimitives( frontPass, FRONT_PASS, "fragmentFront" );
			frontPass.endPass();

			PassBuilder transparentPass = p_graph.pass( Key { PASS } );
			transparentPass.settings( { E_SETTING::CLEAR_COLOR, E_SETTING::BLEND_ADDITIVE } )
				.clearColor( VEC4F_ZERO )
				.in( "Depth" )
				.as( "depth" )
				.in( Key { FRONT_DISTANCE } )
				.as( "frontDepth" )
				.out( Key { FRONT } )
				.out( Key { ACCUMULATION } )
				.out( Key { ABSORBANCE } );
			_addPrimitives( transparentPass, PASS, "fragmentTransparent" );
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

	  private:
		struct Primitive
		{
			std::string_view name;
			std::string_view shader;
			std::string_view geometry;
			std::string_view indirect;
		};

		static constexpr std::array<Primitive, 7> PRIMITIVES {
			Primitive { "Sphere",
						"sphere.slang",
						Geometry::Sphere::GEOMETRY_SPHERES,
						Geometry::Sphere::INDIRECT_SPHERES },
			Primitive { "Cylinder",
						"cylinder.slang",
						Geometry::Cylinder::GEOMETRY_CYLINDERS,
						Geometry::Cylinder::INDIRECT_CYLINDERS },
			Primitive { "Ribbon",
						"ribbon.slang",
						Geometry::Ribbon::GEOMETRY_RIBBONS,
						Geometry::Ribbon::INDIRECT_RIBBONS },
			Primitive { "SES.ConvexPatch",
						"ses/sesdf/convex_patch.slang",
						Geometry::SES::GEOMETRY_CONVEX_PATCHES,
						Geometry::SES::INDIRECT_CONVEX_PATCHES },
			Primitive { "SES.CirclePatch",
						"ses/sesdf/circle_patch.slang",
						Geometry::SES::GEOMETRY_CIRCLE_PATCHES,
						Geometry::SES::INDIRECT_CIRCLE_PATCHES },
			Primitive { "SES.SegmentPatch",
						"ses/sesdf/segment_patch.slang",
						Geometry::SES::GEOMETRY_SEGMENT_PATCHES,
						Geometry::SES::INDIRECT_SEGMENT_PATCHES },
			Primitive { "SES.ConcavePatch",
						"ses/sesdf/concave_patch.slang",
						Geometry::SES::GEOMETRY_CONCAVE_PATCHES,
						Geometry::SES::INDIRECT_CONCAVE_PATCHES }
		};

		static void _addPrimitives(
			PassBuilder &		   p_pass,
			const std::string_view p_prefix,
			const std::string_view p_fragmentEntryPoint
		)
		{
			using namespace Desc;

			for ( const Primitive & primitive : PRIMITIVES )
			{
				p_pass.in( E_RESOURCE_TYPE::GEOMETRY, Key { primitive.geometry } )
					.in( E_RESOURCE_TYPE::BUFFER, Key { primitive.indirect } )
					.program( Key { p_prefix } + "." + Key { primitive.name } )
					.shader( FilePath { primitive.shader } )
					.entryPoints( { "vertexTransparent", Key { p_fragmentEntryPoint } } )
					.draw( Key { primitive.geometry }, E_PRIMITIVE::TRIANGLES )
					.endProgram();
			}
		}
	};
} // namespace VTX::Renderer::Builder
