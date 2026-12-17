#pragma once

#include "renderer/color.hpp"
#include "renderer/geometry/ribbon.hpp"
#include "renderer/layout/flag.hpp"
#include "renderer/representation.hpp"
#include "renderer/source/system.hpp"
#include <core/struct/topology.hpp>
#include <span>
#include <util/math/range.hpp>
#include <util/uid.hpp>
#include <vector>

namespace VTX::Renderer::Builder::System
{
	struct ResidueAttribute
	{
		using Construction = Geometry::Ribbon::Construction;

		static std::vector<UID32> buildIds(
			const Util::Math::Range<UID32> & p_residueUids,
			const Construction &			 p_construction
		);

		static std::vector<uint8_t> buildTypes(
			const Core::Struct::Topology & p_topology,
			const Construction &		   p_construction
		);

		static std::vector<PaletteIndex> buildColors(
			const Source::System & p_source,
			const Source::Key	   p_system,
			const Construction &   p_construction
		);

		static std::vector<RepresentationIndex> buildRepresentations(
			const Construction &				 p_construction,
			std::span<const RepresentationIndex> p_atomRepresentations
		);

		static std::vector<Layout::Flag> buildFlags(
			const Construction &		  p_construction,
			std::span<const Layout::Flag> p_atomFlags
		);

		static std::vector<Vec4f> buildPositions(
			const Construction &   p_construction,
			std::span<const Vec3f> p_positions
		);

		static std::vector<Vec3f> buildDirections(
			const Construction &   p_construction,
			std::span<const Vec3f> p_positions
		);
	};
} // namespace VTX::Renderer::Builder::System
