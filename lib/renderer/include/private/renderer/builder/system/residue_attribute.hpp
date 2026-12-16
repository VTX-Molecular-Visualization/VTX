#pragma once

#include "renderer/caches.hpp"
#include "renderer/color.hpp"
#include "renderer/geometry/ribbon.hpp"
#include "renderer/representation.hpp"
#include <span>
#include <vector>

namespace VTX::Renderer::Builder::System
{
	struct ResidueAttribute
	{
		using Construction = Geometry::Ribbon::Construction;

		static std::vector<UID32> buildIds( const Cache::System & p_system, const Construction & p_construction );

		static std::vector<uint8_t> buildTypes( const Cache::System & p_system, const Construction & p_construction );

		static std::vector<PaletteIndex> buildColors(
			const Cache::System & p_system,
			const Construction &  p_construction
		);

		static std::vector<RepresentationIndex> buildRepresentations(
			const Construction &				 p_construction,
			std::span<const RepresentationIndex> p_atomRepresentations
		);

		static std::vector<Flag> buildFlags( const Construction & p_construction, std::span<const Flag> p_atomFlags );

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
