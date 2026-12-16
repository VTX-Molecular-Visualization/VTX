#pragma once

#include "renderer/caches.hpp"
#include "renderer/representation.hpp"
#include "renderer/resource_handler.hpp"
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
		};

		static Cache::Representation buildCache( const VTX::Renderer::Representation & p_representation );

		static void refreshCache( Cache::Representation & p_cache );

		static std::vector<Data> build( const ResourcePool<Cache::Representation> & p_representations );
	};
} // namespace VTX::Renderer::Builder::State
