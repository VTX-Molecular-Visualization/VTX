#pragma once

#include "renderer/caches.hpp"
#include "renderer/color.hpp"
#include "renderer/representation.hpp"
#include <util/ecs.hpp>
#include <vector>

namespace VTX::Renderer::Builder::System
{
	struct AtomAttribute
	{
		static std::vector<PaletteIndex>		buildColors( const Cache::System & p_system );
		static std::vector<RepresentationIndex> buildRepresentations( const Cache::System & p_system );
		static std::vector<Flag>				buildFlags( const Cache::System & p_system );

		static RepresentationIndex representationIndex( const Cache::System & p_system, const Entity p_preset );
	};
} // namespace VTX::Renderer::Builder::System
