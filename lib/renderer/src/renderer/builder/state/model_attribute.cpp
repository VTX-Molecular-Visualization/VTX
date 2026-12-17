#include "renderer/builder/state/model_attribute.hpp"
#include <util/math.hpp>

namespace VTX::Renderer::Builder::State
{
	namespace
	{
		ModelAttribute::Data _build( const Cache::Camera & p_camera, const Mat4f & p_transform )
		{
			const Mat4f matrixModelView	   = p_camera.matView * p_transform;
			const Mat4f matrixModelViewInv = Util::Math::inverse( matrixModelView );
			const Mat4f matrixNormal	   = Util::Math::transpose( matrixModelViewInv );

			return ModelAttribute::Data { matrixModelView, matrixModelViewInv, matrixNormal };
		}
	} // namespace

	std::vector<ModelAttribute::Data> ModelAttribute::build(
		const Cache::Camera &							   p_camera,
		const ResourceHandler<Cache::Model, Source::Key> & p_models
	)
	{
		return p_models.toHandleArray(
			_build( p_camera, Mat4f { 1.f } ),
			[ & ]( const Cache::Model & p_model ) { return _build( p_camera, p_model.transform ); }
		);
	}
} // namespace VTX::Renderer::Builder::State
