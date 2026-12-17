#pragma once

#include "renderer/cache/camera.hpp"
#include <util/types.hpp>

namespace VTX::Renderer::Builder::State
{
	struct CameraAttribute
	{
		struct Data
		{
			Mat4f matrixView;
			Mat4f matrixProjection;
			Mat4f matrixViewInverse;
			Mat4f matrixViewInverseTranspose;
			Vec3f position;
			Vec4f clipInfos;
			Vec2i resolution;
			bool  isPerspective;
			float tanHalfFov;
		};

		static Data build( const Cache::Camera & p_camera, const size_t p_width, const size_t p_height );
	};
} // namespace VTX::Renderer::Builder::State
