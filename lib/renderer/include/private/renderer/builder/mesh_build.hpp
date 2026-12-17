#pragma once

#include "renderer/context/context_wrapper.hpp"
#include "renderer/descriptors.hpp"
#include "renderer/geometry/geometries.hpp"
#include "renderer/layout/layouts.hpp"
#include <core/struct/mesh.hpp>

namespace VTX::Renderer::Builder
{
	struct MeshRegistry
	{
		static void clear( Layouts & p_layouts, Geometries & p_geometries );

		static void registerMesh(
			Geometries &			   p_geometries,
			Layouts &				   p_layouts,
			const Desc::Handle		   p_handle,
			const Core::Struct::Mesh & p_mesh
		);

		static void allocateInputs(
			Context::ContextWrapper & p_context,
			Geometries &			  p_geometries,
			Layouts &				  p_layouts
		);

		static void upload(
			Context::ContextWrapper &  p_context,
			Geometries &			   p_geometries,
			Layouts &				   p_layouts,
			const Desc::Handle		   p_handle,
			const Core::Struct::Mesh & p_mesh
		);
	};
} // namespace VTX::Renderer::Builder
