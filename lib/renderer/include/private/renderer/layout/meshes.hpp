#pragma once

#include "base_layout.hpp"
#include <core/struct/mesh.hpp>
#include <string_view>

namespace VTX::Renderer::Layout
{
	enum struct MESH_ATTR : uint8_t
	{
		POSITION,
		NORMAL
	};

	class Meshes : public BaseLayout<MESH_ATTR>
	{
	  public:
		static constexpr std::string_view POSITIONS = "Meshes.Positions";
		static constexpr std::string_view NORMALS	= "Meshes.Normals";

		Meshes() :
			BaseLayout( {
				{ Desc::Key { POSITIONS }, Desc::E_TYPE::VEC3F, Desc::Key { "positions" } },
				{ Desc::Key { NORMALS }, Desc::E_TYPE::VEC3F, Desc::Key { "normals" } },
			} )
		{
		}

		void registerMesh( const Desc::Handle p_handle, const Core::Struct::Mesh & p_mesh )
		{ add( p_handle, static_cast<Index>( p_mesh.vertices.size() ) ); }

		void upload(
			Context::ContextWrapper &  p_context,
			const Desc::Handle		   p_handle,
			const Core::Struct::Mesh & p_mesh
		)
		{
			BaseLayout::upload<MESH_ATTR::POSITION, Vec3f>( p_context, p_handle, p_mesh.vertices );
			BaseLayout::upload<MESH_ATTR::NORMAL, Vec3f>( p_context, p_handle, p_mesh.normals );
		}
	};
} // namespace VTX::Renderer::Layout
