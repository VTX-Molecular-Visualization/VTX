#pragma once

#include "renderer/cache/representation.hpp"
#include "renderer/color.hpp"
#include "renderer/layout/flag.hpp"
#include "renderer/representation.hpp"
#include "renderer/resource_handler.hpp"
#include "renderer/source/system.hpp"
#include <vector>

namespace VTX::Renderer::Builder::System
{
	struct AtomAttribute
	{
		using Representations = ResourceHandler<Cache::Representation, Source::Key>;

		static std::vector<PaletteIndex> buildColors( const Source::System & p_source, const Source::Key p_system );

		static std::vector<RepresentationIndex> buildRepresentations(
			const Source::System &	p_source,
			const Source::Key		p_system,
			const Representations & p_representations
		);

		static std::vector<Layout::Flag> buildFlags( const Source::System & p_source, const Source::Key p_system );

		static RepresentationIndex representationIndex(
			const Representations & p_representations,
			const Source::Key		p_representation
		);
	};
} // namespace VTX::Renderer::Builder::System
