#pragma once

#include "renderer/cache/transparency.hpp"
#include "renderer/geometry/cylinder.hpp"
#include "renderer/geometry/ribbon.hpp"
#include "renderer/geometry/ses.hpp"
#include "renderer/geometry/sphere.hpp"
#include "renderer/graph_builder.hpp"
#include <array>
#include <string_view>

namespace VTX::Renderer::Builder
{
	struct Primitive
	{
		std::string_view name;
		std::string_view shader;
		std::string_view geometry;
		std::string_view indirect;
		bool Cache::Transparency::* flag;

		bool isIn( const Cache::Transparency & p_transparency ) const { return p_transparency.*flag; }

		void addTo(
			PassBuilder &		   p_pass,
			const Desc::Key &	   p_program,
			const std::string_view p_vertexEntryPoint,
			const std::string_view p_fragmentEntryPoint
		) const
		{
			p_pass.in( Desc::E_RESOURCE_TYPE::GEOMETRY, Desc::Key { geometry } )
				.in( Desc::E_RESOURCE_TYPE::BUFFER, Desc::Key { indirect } )
				.program( p_program )
				.shader( FilePath { shader } )
				.entryPoints( { Desc::Key { p_vertexEntryPoint }, Desc::Key { p_fragmentEntryPoint } } )
				.draw( Desc::Key { geometry }, Desc::E_PRIMITIVE::TRIANGLES )
				.endProgram();
		}
	};

	inline constexpr std::array<Primitive, 7> PRIMITIVES { Primitive { "Sphere",
																	   "sphere.slang",
																	   Geometry::Sphere::GEOMETRY_SPHERES,
																	   Geometry::Sphere::INDIRECT_SPHERES,
																	   &Cache::Transparency::sphere },
														   Primitive { "Cylinder",
																	   "cylinder.slang",
																	   Geometry::Cylinder::GEOMETRY_CYLINDERS,
																	   Geometry::Cylinder::INDIRECT_CYLINDERS,
																	   &Cache::Transparency::cylinder },
														   Primitive { "Ribbon",
																	   "ribbon.slang",
																	   Geometry::Ribbon::GEOMETRY_RIBBONS,
																	   Geometry::Ribbon::INDIRECT_RIBBONS,
																	   &Cache::Transparency::ribbon },
														   Primitive { "SES.ConvexPatch",
																	   "ses/sesdf/convex_patch.slang",
																	   Geometry::SES::GEOMETRY_CONVEX_PATCHES,
																	   Geometry::SES::INDIRECT_CONVEX_PATCHES,
																	   &Cache::Transparency::ses },
														   Primitive { "SES.CirclePatch",
																	   "ses/sesdf/circle_patch.slang",
																	   Geometry::SES::GEOMETRY_CIRCLE_PATCHES,
																	   Geometry::SES::INDIRECT_CIRCLE_PATCHES,
																	   &Cache::Transparency::ses },
														   Primitive { "SES.SegmentPatch",
																	   "ses/sesdf/segment_patch.slang",
																	   Geometry::SES::GEOMETRY_SEGMENT_PATCHES,
																	   Geometry::SES::INDIRECT_SEGMENT_PATCHES,
																	   &Cache::Transparency::ses },
														   Primitive { "SES.ConcavePatch",
																	   "ses/sesdf/concave_patch.slang",
																	   Geometry::SES::GEOMETRY_CONCAVE_PATCHES,
																	   Geometry::SES::INDIRECT_CONCAVE_PATCHES,
																	   &Cache::Transparency::ses } };
} // namespace VTX::Renderer::Builder
