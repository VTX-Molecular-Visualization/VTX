#pragma once

#include "renderer/caches.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/geometry/geometries.hpp"
#include "renderer/layout/layouts.hpp"
#include "renderer/resource_handler.hpp"

namespace VTX::Renderer::Builder
{
	struct MeshRegistry
	{
		static void clear( Layouts & p_layouts, Geometries & p_geometries );

		static void registerMesh(
			const ResourcePool<Cache::Mesh> & p_meshes,
			Geometries &					  p_geometries,
			Layouts &						  p_layouts,
			const Desc::Handle				  p_handle
		);

		static void upload(
			Context::ContextWrapper &		  p_context,
			const ResourcePool<Cache::Mesh> & p_meshes,
			Geometries &					  p_geometries,
			Layouts &						  p_layouts
		);
	};
} // namespace VTX::Renderer::Builder
