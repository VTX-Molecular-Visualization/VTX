#include "renderer/builder/state/camera_attribute.hpp"
#include <cmath>
#include <util/math.hpp>

namespace VTX::Renderer::Builder::State
{
	CameraAttribute::Data CameraAttribute::build(
		const Cache::Camera & p_camera,
		const size_t		  p_width,
		const size_t		  p_height
	)
	{
		const Mat4f matrixViewInverse = Util::Math::inverse( p_camera.matView );

		return Data {
			p_camera.matView,
			p_camera.matProj,
			matrixViewInverse,
			Util::Math::transpose( matrixViewInverse ),
			p_camera.position,
			Vec4f(
				p_camera.camera.near * p_camera.camera.far,
				p_camera.camera.far,
				p_camera.camera.far - p_camera.camera.near,
				p_camera.camera.near
			),
			Vec2i( static_cast<int>( p_width ), static_cast<int>( p_height ) ),
			p_camera.camera.projection == PROJECTION::PERSPECTIVE,
			std::tan( Util::Math::radians( p_camera.camera.fov ) * 0.5f ),
		};
	}
} // namespace VTX::Renderer::Builder::State
