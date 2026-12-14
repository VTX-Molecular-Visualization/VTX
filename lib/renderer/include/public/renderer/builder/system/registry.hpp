#pragma once

#include "renderer/caches.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/geometry/geometries.hpp"
#include "renderer/layout/layouts.hpp"
#include "renderer/resource_handler.hpp"
#include <unordered_set>

namespace VTX::Renderer::Builder::System
{
	struct Registry
	{
		static void clearSystemRanges(
			Layouts &						   p_layouts,
			Geometries &					   p_geometries,
			std::unordered_set<Desc::Handle> & p_geometryRefreshSystems
		);

		static void removeSystemConstruction(
			Context::ContextWrapper & p_context,
			Geometries &			  p_geometries,
			const Desc::Handle		  p_handle
		);

		static void registerSystem(
			const ResourcePool<Cache::System> & p_systems,
			Geometries &						p_geometries,
			Layouts &							p_layouts,
			const Desc::Handle					p_handle
		);
	};
} // namespace VTX::Renderer::Builder::System
