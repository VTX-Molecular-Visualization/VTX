#pragma once

#include "base_layout.hpp"
#include <string_view>

namespace VTX::Renderer::Layout
{
	enum struct VOXEL_ATTR : uint8_t
	{
		MINS,
		MAXS
	};

	class Voxels : public BaseLayout<VOXEL_ATTR>
	{
	  public:
		Voxels() :
			BaseLayout( {
				{ Desc::Key { VOXELS_MINS }, Desc::E_TYPE::VEC3F, Desc::Key { "voxelMins" } },
				{ Desc::Key { VOXELS_MAXS }, Desc::E_TYPE::VEC3F, Desc::Key { "voxelMaxs" } },
			} )
		{
		}

		void resizeStorage( Context::ContextWrapper & p_context, const Index p_size )
		{
			clear();
			add( Desc::NO_HANDLE, p_size );
			resize( p_context );
		}

	  private:
		static constexpr std::string_view VOXELS_MINS = "Voxels.Mins";
		static constexpr std::string_view VOXELS_MAXS = "Voxels.Maxs";
	};
} // namespace VTX::Renderer::Layout
