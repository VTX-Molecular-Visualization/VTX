#include "renderer/builder/state/model_attribute.hpp"
#include <util/math.hpp>

namespace VTX::Renderer::Builder::State
{
	namespace
	{
		template<typename Resources>
		void _assignIndexes( Resources & p_resources, uint32_t & p_modelIndex )
		{
			for ( const auto entry : p_resources.entries() )
			{
				p_resources.get( entry.handle ).modelIndex = p_modelIndex++;
			}
		}

		template<typename Resources>
		void _append(
			std::vector<ModelAttribute::Data> & p_data,
			const Resources &					p_resources,
			const Cache::Camera &				p_camera
		)
		{
			for ( const auto entry : p_resources.entries() )
			{
				const Mat4f matrixModelView	   = p_camera.matView * entry.resource.transform;
				const Mat4f matrixModelViewInv = Util::Math::inverse( matrixModelView );
				const Mat4f matrixNormal	   = Util::Math::transpose( matrixModelViewInv );

				p_data.emplace_back( ModelAttribute::Data { matrixModelView, matrixModelViewInv, matrixNormal } );
			}
		}
	} // namespace

	void ModelAttribute::assignIndexes( ResourcePool<Cache::System> & p_systems, ResourcePool<Cache::Mesh> & p_meshes )
	{
		uint32_t modelIndex = 0;

		_assignIndexes( p_systems, modelIndex );
		_assignIndexes( p_meshes, modelIndex );
	}

	std::vector<ModelAttribute::Data> ModelAttribute::build(
		const Cache::Camera &				p_camera,
		const ResourcePool<Cache::System> & p_systems,
		const ResourcePool<Cache::Mesh> &	p_meshes
	)
	{
		std::vector<Data> data;
		data.reserve( p_systems.size() + p_meshes.size() );

		_append( data, p_systems, p_camera );
		_append( data, p_meshes, p_camera );

		return data;
	}
} // namespace VTX::Renderer::Builder::State
