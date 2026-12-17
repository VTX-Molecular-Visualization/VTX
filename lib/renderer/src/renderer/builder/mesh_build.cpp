#include "renderer/builder/mesh_build.hpp"

namespace VTX::Renderer::Builder
{
	void MeshRegistry::clear( Layouts & p_layouts, Geometries & p_geometries )
	{
		p_layouts.meshes.clear();
		p_geometries.triangles.clear();
	}

	void MeshRegistry::registerMesh(
		Geometries &			   p_geometries,
		Layouts &				   p_layouts,
		const Desc::Handle		   p_handle,
		const Core::Struct::Mesh & p_mesh
	)
	{
		p_layouts.meshes.registerMesh( p_handle, p_mesh );
		p_geometries.triangles.registerMesh( p_handle, p_mesh );
	}

	void MeshRegistry::allocateInputs(
		Context::ContextWrapper & p_context,
		Geometries &			  p_geometries,
		Layouts &				  p_layouts
	)
	{
		p_layouts.meshes.resize( p_context );
		p_geometries.triangles.resize( p_context );
	}

	void MeshRegistry::upload(
		Context::ContextWrapper &  p_context,
		Geometries &			   p_geometries,
		Layouts &				   p_layouts,
		const Desc::Handle		   p_handle,
		const Core::Struct::Mesh & p_mesh
	)
	{
		p_layouts.meshes.upload( p_context, p_handle, p_mesh );
		p_geometries.triangles.uploadIndexes( p_context, p_handle );
	}
} // namespace VTX::Renderer::Builder
