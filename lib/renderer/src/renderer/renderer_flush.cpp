#include "renderer/renderer_flush.hpp"
#include "renderer/builder/mesh_build.hpp"
#include "renderer/builder/post_process/shading.hpp"
#include "renderer/builder/render_graph_build.hpp"
#include "renderer/builder/state/camera.hpp"
#include "renderer/builder/state/color_layout.hpp"
#include "renderer/builder/state/color_layout_attribute.hpp"
#include "renderer/builder/state/graphics_config.hpp"
#include "renderer/builder/state/model.hpp"
#include "renderer/builder/state/representation.hpp"
#include "renderer/builder/system/atom_layout.hpp"
#include "renderer/builder/system/atom_attribute.hpp"
#include "renderer/builder/system/registry.hpp"
#include "renderer/builder/system/residue_attribute.hpp"
#include "renderer/builder/system/residue_layout.hpp"
#include "renderer/builder/system/visibility.hpp"
#include <util/enum.hpp>
#include <util/logger.hpp>
#include <vector>

namespace VTX::Renderer
{
	namespace
	{
		using RendererDirty		  = Cache::E_RENDERER_DIRTY;
		using RepresentationDirty = Cache::E_REPRESENTATION_DIRTY;
		using SystemDirty		  = Cache::E_SYSTEM_DIRTY;

		template<typename E>
		bool _hasDirty( const E p_flags, const E p_bit )
		{
			return Util::Enum::hasAnyBit( p_flags, p_bit );
		}
	} // namespace

	void Renderer::_flushDirty() { Flush( *this ).run(); }

	Renderer::Flush::Flush( Renderer & p_renderer ) : _renderer( p_renderer ), _impl( *p_renderer._impl ) {}

	void Renderer::Flush::run()
	{
		const RendererDirty & dirty = _impl.dirtyRenderer;

		_collectDirty();

		_fullRefresh		 = Util::Enum::hasAllBits( dirty, RendererDirty::ALL );
		_updateModels		 = _fullRefresh || _hasDirty( dirty, RendererDirty::MODELS );
		_updateDrawRanges	 = _fullRefresh || _hasDirty( dirty, RendererDirty::DRAW_RANGES );
		_updateCommandBuffer = _fullRefresh || _hasDirty( dirty, RendererDirty::COMMAND_BUFFER );

		if ( _fullRefresh )
		{
			_registerResources();
		}

		_refreshGraph();
		_refreshRepresentations();

		if ( _fullRefresh )
		{
			_uploadResources();
		}

		_uploadVoxels();
		_uploadCamera();

		if ( not _fullRefresh )
		{
			_uploadDirtySystems();
		}

		if ( _updateModels )
		{
			Builder::State::ModelAttribute::assignIndexes( _impl.systems, _impl.meshes );
			Builder::State::Model::upload(
				_impl.context,
				Builder::State::ModelAttribute::build( _impl.camera, _impl.systems, _impl.meshes )
			);
		}

		_refreshSystemGeometries();
		_refreshDrawCommands();
		_loadTextures();
		_uploadStates();
		_renderer._clearDirty();
	}

	void Renderer::Flush::_collectDirty()
	{
		for ( const Impl::DirtySystem & dirty : _impl.dirtySystems )
		{
			if ( not _impl.systems.contains( dirty.handle ) )
			{
				continue;
			}

			_dirtySystems[ dirty.handle ] |= dirty.flags;
		}

		std::vector<Desc::Handle> deletingSystems;
		for ( const auto & [ system, flags ] : _dirtySystems )
		{
			if ( _hasDirty( flags, SystemDirty::DELETING ) )
			{
				deletingSystems.emplace_back( system );
			}
		}

		if ( not deletingSystems.empty() )
		{
			for ( const Desc::Handle system : deletingSystems )
			{
				Builder::System::Registry::removeSystemConstruction( _impl.geometries, system );
				_impl.systems.erase( system );
				_dirtySystems.erase( system );
			}
			std::erase_if(
				_impl.dirtySystems,
				[ this ]( const Impl::DirtySystem & p_dirty ) { return not _impl.systems.contains( p_dirty.handle ); }
			);

			_impl.dirtyRenderer |= RendererDirty::ALL;
		}
		for ( const Impl::DirtyRepresentation & dirty : _impl.dirtyRepresentations )
		{
			if ( not _impl.representations.contains( dirty.handle ) )
			{
				continue;
			}

			_dirtyRepresentations[ dirty.handle ] |= dirty.flags;
		}

		for ( const auto & [ system, flags ] : _dirtySystems )
		{
			if ( _hasDirty( flags, SystemDirty::STRUCTURE ) )
			{
				_impl.dirtyRenderer |= RendererDirty::ALL;
				break;
			}
		}
	}

	void Renderer::Flush::_registerResources()
	{
		Builder::System::Registry::clearSystemRanges(
			_impl.layouts, _impl.geometries, _geometryRefreshSystems
		);
		Builder::MeshRegistry::clear( _impl.layouts, _impl.geometries );

		for ( const auto entry : _impl.systems.entries() )
		{
			Builder::System::Registry::registerSystem(
				_impl.systems, _impl.geometries, _impl.layouts, entry.handle
			);
			_geometryRefreshSystems.insert( entry.handle );
		}
		for ( const auto entry : _impl.meshes.entries() )
		{
			Builder::MeshRegistry::registerMesh(
				_impl.meshes, _impl.geometries, _impl.layouts, entry.handle
			);
		}
	}

	void Renderer::Flush::_refreshGraph()
	{
		const RendererDirty & dirty = _impl.dirtyRenderer;

		if ( _fullRefresh || _hasDirty( dirty, RendererDirty::GRAPH ) )
		{
			_graphChanged = Builder::RenderGraphRuntime::refreshGraph(
				_impl.graphicsConfig.data,
				_impl.config,
				_impl.graph,
				_impl.queue,
				_impl.layouts,
				_impl.geometries
			);
			if ( _graphChanged )
			{
				_renderer._rebuildCommandBuffer();
			}
		}

		_updateGraphicsConfig = _fullRefresh || _graphChanged || _hasDirty( dirty, RendererDirty::GRAPHICS_CONFIG );
		_updateColorLayout	  = _fullRefresh || _graphChanged || _hasDirty( dirty, RendererDirty::COLOR_LAYOUT );
	}

	void Renderer::Flush::_refreshRepresentations()
	{
		if ( _fullRefresh )
		{
			_dirtyRepresentations.clear();
			for ( const auto entry : _impl.representations.entries() )
			{
				_dirtyRepresentations.emplace( entry.handle, RepresentationDirty::ALL );
			}
		}

		_updateRepresentations = _fullRefresh || _hasDirty( _impl.dirtyRenderer, RendererDirty::REPRESENTATIONS )
								 || not _dirtyRepresentations.empty();

		for ( const auto & [ representation, flags ] : _dirtyRepresentations )
		{
			Builder::State::RepresentationAttribute::refreshCache( _impl.representations.get( representation ) );
		}

		if ( _updateRepresentations )
		{
			for ( const auto entry : _impl.systems.entries() )
			{
				_dirtySystems[ entry.handle ] |= SystemDirty::REPRESENTATION;
			}
		}
	}

	void Renderer::Flush::_uploadResources()
	{
		Builder::System::AtomLayout::allocateInputs( _impl.context, _impl.layouts );

		for ( const auto entry : _impl.systems.entries() )
		{
			_uploadAtoms( entry.handle, _impl.systems.get( entry.handle ) );
		}

		_refreshGeometryVisibilities();
		_geometryVisibilityRefreshed = true;

		_rebuildSystemGeometries();
		_geometryIndexesUploaded = true;

		Builder::MeshRegistry::upload(
			_impl.context, _impl.meshes, _impl.geometries, _impl.layouts
		);
	}

	void Renderer::Flush::_uploadVoxels()
	{
		if ( not _fullRefresh && not _hasDirty( _impl.dirtyRenderer, RendererDirty::VOXELS ) )
		{
			return;
		}

		_impl.geometries.grid.setVoxelCount( _impl.voxels.mins.size() );
		_impl.layouts.voxels.resizeStorage( _impl.context, _impl.geometries.grid.voxelCount() );

		_impl.layouts.voxels.upload<Layout::VOXEL_ATTR::MINS, Vec3f>(
			_impl.context, Desc::NO_HANDLE, std::span<const Vec3f> { _impl.voxels.mins }
		);
		_impl.layouts.voxels.upload<Layout::VOXEL_ATTR::MAXS, Vec3f>(
			_impl.context, Desc::NO_HANDLE, std::span<const Vec3f> { _impl.voxels.maxs }
		);

		_updateDrawRanges = true;
	}

	void Renderer::Flush::_uploadCamera()
	{
		if ( not _fullRefresh && not _hasDirty( _impl.dirtyRenderer, RendererDirty::CAMERA ) )
		{
			return;
		}

		Builder::State::Camera::upload(
			_impl.context,
			Builder::State::CameraAttribute::build( _impl.camera, _impl.width, _impl.height )
		);
		_updateModels = true;
	}

	void Renderer::Flush::_uploadDirtySystems()
	{
		Context::ContextWrapper & context	 = _impl.context;
		Layouts &				  layouts	 = _impl.layouts;
		Geometries &			  geometries = _impl.geometries;

		for ( const auto & [ system, flags ] : _dirtySystems )
		{
			const Cache::System & cache = _impl.systems.get( system );

			if ( _hasDirty( flags, SystemDirty::TRANSFORM ) )
			{
				_updateModels = true;
			}
			if ( _hasDirty( flags, SystemDirty::TRAJECTORY ) )
			{
				Builder::System::AtomLayout::uploadPositions( context, layouts, system, cache.data.trajectory );
				_uploadResiduePositions( system, cache.data.trajectory );
				if ( geometries.ses.built( system ) )
				{
					geometries.ses.invalidateForRecompute( system );
					_geometryRefreshSystems.insert( system );
				}
			}
			if ( _hasDirty( flags, SystemDirty::COLOR ) )
			{
				Builder::System::AtomLayout::uploadColors(
					context, layouts, system, Builder::System::AtomAttribute::buildColors( cache )
				);
				_uploadResidues( system, cache );
			}
			if ( _hasDirty( flags, SystemDirty::REPRESENTATION ) )
			{
				const std::vector<RepresentationIndex> atomRepresentations
					= Builder::System::AtomAttribute::buildRepresentations( cache );
				Builder::System::AtomLayout::uploadRepresentations( context, layouts, system, atomRepresentations );
				_geometryRefreshSystems.insert( system );
			}
			if ( _hasDirty( flags, SystemDirty::VISIBILITY ) )
			{
				_geometryRefreshSystems.insert( system );
			}
			if ( _hasDirty( flags, SystemDirty::SELECTION ) )
			{
				const std::vector<Flag> atomFlags = Builder::System::AtomAttribute::buildFlags( cache );
				Builder::System::AtomLayout::uploadSelection( context, layouts, system, atomFlags );
				_geometryRefreshSystems.insert( system );
			}
		}
	}

	void Renderer::Flush::_refreshSystemGeometries()
	{
		if ( not _geometryVisibilityRefreshed )
		{
			_refreshGeometryVisibilities();
		}

		if ( _geometryRefreshSystems.empty() )
		{
			return;
		}

		if ( not _geometryIndexesUploaded )
		{
			_rebuildSystemGeometries();
		}

		_updateDrawRanges = true;
	}

	void Renderer::Flush::_refreshGeometryVisibilities()
	{
		for ( const Desc::Handle system : _geometryRefreshSystems )
		{
			_refreshGeometryVisibility( system );
		}

		std::vector<Desc::Handle> lostSystems = _impl.geometries.ses.takeLostSystems();
		while ( not lostSystems.empty() )
		{
			for ( const Desc::Handle system : lostSystems )
			{
				_impl.geometries.ses.invalidateForRecompute( system );
				_geometryRefreshSystems.insert( system );
				_refreshGeometryVisibility( system );
			}
			lostSystems = _impl.geometries.ses.takeLostSystems();
		}
	}

	void Renderer::Flush::_refreshGeometryVisibility( const Desc::Handle p_system )
	{
		Builder::System::Visibility::refreshGeometryVisibility(
			_impl.context,
			_impl.systems,
			_impl.representations,
			_impl.layouts,
			_impl.geometries,
			p_system
		);
	}

	void Renderer::Flush::_rebuildSystemGeometries()
	{
		Context::ContextWrapper & context	 = _impl.context;
		Layouts &				  layouts	 = _impl.layouts;
		Geometries &			  geometries = _impl.geometries;

		Builder::System::ResidueLayout::allocateInputs( context, layouts );

		for ( const auto entry : _impl.systems.entries() )
		{
			const Cache::System & cache = _impl.systems.get( entry.handle );
			_uploadResidues( entry.handle, cache );
			_uploadResiduePositions( entry.handle, cache.data.trajectory );
		}

		geometries.resizeSystems( context );

		for ( const auto entry : _impl.systems.entries() )
		{
			geometries.uploadIndexes( context, entry.handle );
		}
	}

	void Renderer::Flush::_uploadAtoms( const Desc::Handle p_system, const Cache::System & p_cache )
	{
		Context::ContextWrapper & context = _impl.context;
		Layouts &				  layouts = _impl.layouts;

		Builder::System::AtomLayout::uploadSymbols( context, layouts, p_system, p_cache.data.topology->atomSymbols );
		Builder::System::AtomLayout::uploadIds( context, layouts, p_system, p_cache.data.atomUids->toStdVector() );
		Builder::System::AtomLayout::uploadPositions( context, layouts, p_system, p_cache.data.trajectory );
		Builder::System::AtomLayout::uploadColors(
			context, layouts, p_system, Builder::System::AtomAttribute::buildColors( p_cache )
		);
		Builder::System::AtomLayout::uploadRepresentations(
			context, layouts, p_system, Builder::System::AtomAttribute::buildRepresentations( p_cache )
		);
		Builder::System::AtomLayout::uploadSelection(
			context, layouts, p_system, Builder::System::AtomAttribute::buildFlags( p_cache )
		);
	}

	void Renderer::Flush::_uploadResidues( const Desc::Handle p_system, const Cache::System & p_cache )
	{
		using Builder::System::ResidueAttribute;
		using Builder::System::ResidueLayout;

		const Geometry::Ribbon::Construction * const construction = _ribbonConstruction( p_system );
		if ( construction == nullptr )
		{
			return;
		}

		Context::ContextWrapper & context = _impl.context;
		Layouts &				  layouts = _impl.layouts;

		ResidueLayout::uploadIds( context, layouts, p_system, ResidueAttribute::buildIds( p_cache, *construction ) );
		ResidueLayout::uploadTypes(
			context, layouts, p_system, ResidueAttribute::buildTypes( p_cache, *construction )
		);
		ResidueLayout::uploadColors(
			context, layouts, p_system, ResidueAttribute::buildColors( p_cache, *construction )
		);
		ResidueLayout::uploadRepresentations(
			context,
			layouts,
			p_system,
			ResidueAttribute::buildRepresentations(
				*construction, Builder::System::AtomAttribute::buildRepresentations( p_cache )
			)
		);
		ResidueLayout::uploadSelection(
			context,
			layouts,
			p_system,
			ResidueAttribute::buildFlags( *construction, Builder::System::AtomAttribute::buildFlags( p_cache ) )
		);
	}

	void Renderer::Flush::_uploadResiduePositions( const Desc::Handle p_system, std::span<const Vec3f> p_positions )
	{
		using Builder::System::ResidueAttribute;
		using Builder::System::ResidueLayout;

		const Geometry::Ribbon::Construction * const construction = _ribbonConstruction( p_system );
		if ( construction == nullptr )
		{
			return;
		}

		Context::ContextWrapper & context = _impl.context;
		Layouts &				  layouts = _impl.layouts;

		ResidueLayout::uploadPositions(
			context, layouts, p_system, ResidueAttribute::buildPositions( *construction, p_positions )
		);
		ResidueLayout::uploadDirections(
			context, layouts, p_system, ResidueAttribute::buildDirections( *construction, p_positions )
		);
	}

	const Geometry::Ribbon::Construction * Renderer::Flush::_ribbonConstruction( const Desc::Handle p_system ) const
	{
		const Geometry::Ribbon & ribbons = _impl.geometries.ribbons;
		if ( ribbons.empty( p_system ) )
		{
			return nullptr;
		}

		return &ribbons.construction( p_system );
	}

	void Renderer::Flush::_refreshDrawCommands()
	{
		if ( _updateDrawRanges )
		{
			_impl.geometries.buildDrawRanges( _impl.context, _impl.systems, _impl.meshes );
		}
		if ( _updateCommandBuffer )
		{
			_renderer._rebuildCommandBuffer();
		}
	}

	void Renderer::Flush::_loadTextures()
	{
		Config::Shading & shading = _impl.graphicsConfig.data.shading;

		if ( _hasDirty( _impl.dirtyRenderer, RendererDirty::ENVIRONMENT )
			 && shading.backgroundMode == Config::E_BACKGROUND_MODE::ENVIRONMENT && shading.environmentPath )
		{
			try
			{
				Builder::PostProcess::Shading::loadEnvironment( _impl.context, shading );
			}
			catch ( const std::exception & p_e )
			{
				VTX_ERROR( "Environment update failed: {}", p_e.what() );
				shading.environmentPath.reset();
				_updateGraphicsConfig = true;
			}
		}
		if ( _hasDirty( _impl.dirtyRenderer, RendererDirty::MATERIAL_TEXTURES ) )
		{
			try
			{
				Builder::PostProcess::Shading::loadMaterialTextures( _impl.context, shading );
			}
			catch ( const std::exception & p_e )
			{
				VTX_ERROR( "Material textures update failed: {}", p_e.what() );
				Material & material = shading.material;
				material.albedoTexture.reset();
				material.normalTexture.reset();
				material.metallicTexture.reset();
				material.roughnessTexture.reset();
				material.ambientOcclusionTexture.reset();
				material.emissiveTexture.reset();
				_updateGraphicsConfig = true;
			}
		}
	}

	void Renderer::Flush::_uploadStates()
	{
		if ( _updateRepresentations )
		{
			Builder::State::Representation::upload(
				_impl.context, Builder::State::RepresentationAttribute::build( _impl.representations )
			);
		}
		if ( _updateGraphicsConfig )
		{
			Builder::State::GraphicsConfig::upload( _impl.context, _impl.graphicsConfig.data );
		}
		if ( _updateColorLayout )
		{
			Builder::State::ColorLayout::upload(
				_impl.context, Builder::State::ColorLayoutAttribute::buildLinearPages( _impl.colorLayout )
			);
		}
	}

	void Renderer::_clearDirty() noexcept
	{
		_impl->dirtyRenderer = RendererDirty::NONE;
		_impl->dirtySystems.clear();
		_impl->dirtyRepresentations.clear();
		_impl->flushRetried = false;
	}
} // namespace VTX::Renderer
