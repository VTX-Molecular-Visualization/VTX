#pragma once

#include "renderer/renderer_impl.hpp"
#include <span>
#include <unordered_map>
#include <unordered_set>

namespace VTX::Renderer
{
	/**
	 * @brief Flush dirty data to the renderer.
	 */
	class Renderer::Flush
	{
	  public:
		/**
		 * @brief Constructor.
		 */
		explicit Flush( Renderer & p_renderer );

		/**
		 * @brief Flush.
		 */
		void run();

	  private:
		/**
		 * @brief Renderer.
		 */
		Renderer &		 _renderer;
		Renderer::Impl & _impl;

		/**
		 * @brief Dirty data to flush.
		 */
		std::unordered_map<Desc::Handle, Cache::E_SYSTEM_DIRTY>			_dirtySystems;
		std::unordered_map<Desc::Handle, Cache::E_REPRESENTATION_DIRTY> _dirtyRepresentations;
		std::unordered_set<Desc::Handle>								_geometryRefreshSystems;

		/**
		 * @brief Flags to indicate what needs to be updated.
		 */
		bool _fullRefresh				  = false;
		bool _graphChanged				  = false;
		bool _geometryVisibilityRefreshed = false;
		bool _geometryIndexesUploaded	  = false;
		bool _updateRepresentations		  = false;
		bool _updateGraphicsConfig		  = false;
		bool _updateColorLayout			  = false;
		bool _updateModels				  = false;
		bool _updateDrawRanges			  = false;
		bool _updateCommandBuffer		  = false;

		/**
		 * @brief Steps.
		 */
		void _collectDirty();
		void _registerResources();
		void _refreshGraph();
		void _refreshRepresentations();
		void _uploadResources();
		void _uploadVoxels();
		void _uploadCamera();
		void _uploadDirtySystems();
		void _refreshSystemGeometries();
		void _refreshGeometryVisibilities();
		void _refreshGeometryVisibility( const Desc::Handle p_system );
		void _rebuildSystemGeometries();
		void _uploadAtoms( const Desc::Handle p_system, const Cache::System & p_cache );
		void _uploadResidues( const Desc::Handle p_system, const Cache::System & p_cache );
		void _uploadResiduePositions( const Desc::Handle p_system, std::span<const Vec3f> p_positions );
		const Geometry::Ribbon::Construction * _ribbonConstruction( const Desc::Handle p_system ) const;
		void _refreshDrawCommands();
		void _loadTextures();
		void _uploadStates();
	};
} // namespace VTX::Renderer
