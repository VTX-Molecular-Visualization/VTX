#include "renderer/builder/mesh_build.hpp"

namespace VTX::Renderer::Builder
{
	void MeshRegistry::clear( Layouts & p_layouts, Geometries & p_geometries )
	{
		p_layouts.meshes.clear();
		p_geometries.triangles.clear();
	}

	void MeshRegistry::registerMesh(
		const ResourcePool<Cache::Mesh> & p_meshes,
		Geometries &					  p_geometries,
		Layouts &						  p_layouts,
		const Desc::Handle				  p_handle
	)
	{
		const Core::Struct::Mesh & mesh = *p_meshes.get( p_handle ).data;
		p_layouts.meshes.registerMesh( p_handle, mesh );
		p_geometries.triangles.registerMesh( p_handle, mesh );
	}

	void MeshRegistry::upload(
		Context::ContextWrapper &		  p_context,
		const ResourcePool<Cache::Mesh> & p_meshes,
		Geometries &					  p_geometries,
		Layouts &						  p_layouts
	)
	{
		p_layouts.meshes.resize( p_context );
		p_geometries.triangles.resize( p_context );

		for ( const auto entry : p_meshes.entries() )
		{
			const Core::Struct::Mesh & mesh = *entry.resource.data;
			p_layouts.meshes.upload( p_context, entry.handle, mesh );
			p_geometries.triangles.uploadIndexes( p_context, entry.handle );
		}
	}
} // namespace VTX::Renderer::Builder
