#pragma once

#include "renderer/cache/camera.hpp"
#include "renderer/cache/model.hpp"
#include "renderer/resource_handler.hpp"
#include "renderer/source/key.hpp"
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

		static std::vector<Data> build(
			const Cache::Camera &							   p_camera,
			const ResourceHandler<Cache::Model, Source::Key> & p_models
		);
	};
} // namespace VTX::Renderer::Builder::State
