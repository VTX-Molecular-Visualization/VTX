#pragma once

#include "renderer/caches.hpp"
#include "renderer/resource_handler.hpp"
#include <util/types.hpp>
#include <vector>

namespace VTX::Renderer::Builder::State
{
	struct ModelAttribute
	{
		struct Data
		{
			Mat4f matrixModelView;
			Mat4f matrixModelViewInverse;
			Mat4f matrixNormal;
		};

		static void assignIndexes( ResourcePool<Cache::System> & p_systems, ResourcePool<Cache::Mesh> & p_meshes );

		static std::vector<Data> build(
			const Cache::Camera &				p_camera,
			const ResourcePool<Cache::System> & p_systems,
			const ResourcePool<Cache::Mesh> &	p_meshes
		);
	};
} // namespace VTX::Renderer::Builder::State
