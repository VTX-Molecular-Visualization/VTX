#pragma once

#include "renderer/descriptors.hpp"
#include <limits>
#include <string_view>
#include <util/exceptions.hpp>

namespace VTX::Renderer::Geometry
{
	class Grid : public Desc::Geometry
	{
	  public:
		static constexpr std::string_view VERTEX_LAYOUT_VOXELS	= "Voxels";
		static constexpr std::string_view GEOMETRY_GRID			= "Grid";
		static constexpr std::string_view INDIRECT_GRID			= "Indirect.Grid";
		static constexpr Desc::Binding	  BINDING_INDIRECT_GRID = 10;
		static constexpr uint32_t		  VERTICES_PER_VOXEL	= 24;

		Grid()
		{
			vertexLayout   = Desc::Key { VERTEX_LAYOUT_VOXELS };
			indirectBuffer = INDIRECT_GRID;
		}

		void clear() { _voxelCount = 0; }

		void setVoxelCount( const size_t p_count )
		{
			if ( p_count > TypeMax<uint32_t> / VERTICES_PER_VOXEL )
			{
				throw GraphicException( "Total grid voxel count exceeds maximum supported value." );
			}

			_voxelCount = static_cast<uint32_t>( p_count );
		}

		uint32_t voxelCount() const { return _voxelCount; }

		[[nodiscard]] std::vector<Desc::DrawIndirectRecord> toDrawIndirectCommands()
		{
			if ( _voxelCount == 0 )
			{
				return {};
			}

			const uint32_t vertexCount = _voxelCount * VERTICES_PER_VOXEL;
			return { Desc::DrawIndirectRecord { Desc::DrawIndirectCommand { vertexCount, 1, 0, 0 }, 0 } };
		}

	  private:
		uint32_t _voxelCount = 0;
	};
} // namespace VTX::Renderer::Geometry
