#pragma once

#include "renderer/caches.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/geometry/geometries.hpp"
#include "renderer/layout/layouts.hpp"
#include "renderer/representation.hpp"
#include "renderer/resource_handler.hpp"

namespace VTX::Renderer::Builder::System
{
	struct Visibility
	{
		static void refreshGeometryVisibility(
			Context::ContextWrapper &					p_context,
			const ResourcePool<Cache::System> &			p_systems,
			const ResourcePool<Cache::Representation> & p_representations,
			Layouts &									p_layouts,
			Geometries &								p_geometries,
			const Desc::Handle							p_handle
		);

	  private:
		static void _constructRibbon(
			const ResourcePool<Cache::System> & p_systems,
			Layouts &							p_layouts,
			Geometries &						p_geometries,
			const Desc::Handle					p_handle
		);

		static void _constructSES(
			Context::ContextWrapper &			p_context,
			const ResourcePool<Cache::System> & p_systems,
			Layouts &							p_layouts,
			Geometries &						p_geometries,
			const Desc::Handle					p_handle,
			const float							p_probeRadius,
			const E_SES_COMPUTE_MODE			p_computeMode,
			const RepresentationIndex			p_representation
		);
	};
} // namespace VTX::Renderer::Builder::System
