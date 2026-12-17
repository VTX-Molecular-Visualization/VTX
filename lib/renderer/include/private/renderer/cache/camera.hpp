#pragma once

#include "renderer/camera.hpp"
#include <util/types.hpp>

namespace VTX::Renderer::Cache
{
	struct Camera
	{
		VTX::Renderer::Camera camera;
		Vec3f				  position { 0.f };
		Mat4f				  matView { 1.f };
		Mat4f				  matProj { 1.f };
	};
} // namespace VTX::Renderer::Cache
