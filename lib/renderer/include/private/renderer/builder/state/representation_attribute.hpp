#pragma once

#include "renderer/cache/representation.hpp"
#include "renderer/representation.hpp"
#include "renderer/resource_handler.hpp"
#include "renderer/source/key.hpp"
#include <vector>

namespace VTX::Renderer::Builder::State
{
	struct RepresentationAttribute
	{
		struct Data
		{
			float sphereRadiusFixed;
			float radiusSphereAdd;
			bool  isSphereRadiusFixed;
			float radiusCylinder;
			bool  cylinderColorBlending;
			bool  ribbonColorBlending;
			float sesProbeRadius;
			float sphereOpacity;
			float cylinderOpacity;
			float ribbonOpacity;
			float sesOpacity;
		};

		static Cache::Representation buildCache( const VTX::Renderer::Representation & p_representation );

		static std::vector<Data> build(
			const ResourceHandler<Cache::Representation, Source::Key> & p_representations
		);
	};
} // namespace VTX::Renderer::Builder::State
