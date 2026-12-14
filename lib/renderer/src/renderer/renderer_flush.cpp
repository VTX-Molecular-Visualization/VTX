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

	Renderer::Flush::Flush( Renderer & p_renderer ) : _renderer( p_renderer ) {}

	void Renderer::Flush::run()
	{
		const RendererDirty & dirty = _renderer._dirtyRenderer;

		_collectDirty();

		_fullRefresh		  = Util::Enum::hasAllBits( dirty, RendererDirty::ALL );
		_updateModels		  = _fullRefresh || _hasDirty( dirty, RendererDirty::MODELS );
		_updateDrawRanges	  = _fullRefresh || _hasDirty( dirty, RendererDirty::DRAW_RANGES );
		_updateGeometryChunks = _fullRefresh || _hasDirty( dirty, RendererDirty::GEOMETRY_CHUNKS );
		_updateExternalPasses = _fullRefresh || _hasDirty( dirty, RendererDirty::EXTERNAL_PASSES );
		_updateCommandBuffer  = _fullRefresh || _hasDirty( dirty, RendererDirty::COMMAND_BUFFER );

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
			Builder::State::ModelAttribute::assignIndexes( _renderer._systems, _renderer._meshes );
			Builder::State::Model::upload(
				_renderer._context,
				Builder::State::ModelAttribute::build( _renderer._camera, _renderer._systems, _renderer._meshes )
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
		for ( const DirtySystem & dirty : _renderer._dirtySystems )
		{
			if ( not _renderer._systems.contains( dirty.handle ) )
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
				Builder::System::Registry::removeSystemConstruction(
					_renderer._context, _renderer._geometries, system
				);
				_renderer._systems.erase( system );
				_dirtySystems.erase( system );
			}
			std::erase_if(
				_renderer._dirtySystems,
				[ this ]( const DirtySystem & p_dirty ) { return not _renderer._systems.contains( p_dirty.handle ); }
			);

			_renderer._dirtyRenderer |= RendererDirty::ALL;
		}
		for ( const DirtyRepresentation & dirty : _renderer._dirtyRepresentations )
		{
			if ( not _renderer._representations.contains( dirty.handle ) )
			{
				continue;
			}

			_dirtyRepresentations[ dirty.handle ] |= dirty.flags;
		}

		for ( const auto & [ system, flags ] : _dirtySystems )
		{
			if ( _hasDirty( flags, SystemDirty::STRUCTURE ) )
			{
				_renderer._dirtyRenderer |= RendererDirty::ALL;
				break;
			}
		}
	}

	void Renderer::Flush::_registerResources()
	{
		Builder::System::Registry::clearSystemRanges(
			_renderer._layouts, _renderer._geometries, _geometryRefreshSystems
		);
		Builder::MeshRegistry::clear( _renderer._layouts, _renderer._geometries );

		for ( const auto entry : _renderer._systems.entries() )
		{
			Builder::System::Registry::registerSystem(
				_renderer._systems, _renderer._geometries, _renderer._layouts, entry.handle
			);
			_geometryRefreshSystems.insert( entry.handle );
		}
		for ( const auto entry : _renderer._meshes.entries() )
		{
			Builder::MeshRegistry::registerMesh(
				_renderer._meshes, _renderer._geometries, _renderer._layouts, entry.handle
			);
		}
	}

	void Renderer::Flush::_refreshGraph()
	{
		const RendererDirty & dirty = _renderer._dirtyRenderer;

		if ( _fullRefresh || _hasDirty( dirty, RendererDirty::GRAPH ) )
		{
			_graphChanged = Builder::RenderGraphRuntime::refreshGraph(
				_renderer._graphicsConfig.data,
				_renderer._config,
				_renderer._graph,
				_renderer._queue,
				_renderer._layouts,
				_renderer._geometries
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
			for ( const auto entry : _renderer._representations.entries() )
			{
				_dirtyRepresentations.emplace( entry.handle, RepresentationDirty::ALL );
			}
		}

		_updateRepresentations = _fullRefresh || _hasDirty( _renderer._dirtyRenderer, RendererDirty::REPRESENTATIONS )
								 || not _dirtyRepresentations.empty();

		for ( const auto & [ representation, flags ] : _dirtyRepresentations )
		{
			Builder::State::RepresentationAttribute::refreshCache( _renderer._representations.get( representation ) );
		}

		if ( _updateRepresentations )
		{
			for ( const auto entry : _renderer._systems.entries() )
			{
				_dirtySystems[ entry.handle ] |= SystemDirty::REPRESENTATION;
			}
		}
	}

	void Renderer::Flush::_uploadResources()
	{
		Builder::System::AtomLayout::allocateInputs( _renderer._context, _renderer._layouts );

		for ( const auto entry : _renderer._systems.entries() )
		{
			_uploadAtoms( entry.handle, _renderer._systems.get( entry.handle ) );
		}

		for ( const auto & system : _geometryRefreshSystems )
		{
			Builder::System::Visibility::refreshGeometryVisibility(
				_renderer._context,
				_renderer._systems,
				_renderer._representations,
				_renderer._layouts,
				_renderer._geometries,
				system
			);
		}
		_geometryVisibilityRefreshed = true;

		_rebuildSystemGeometries();
		_geometryIndexesUploaded = true;

		Builder::MeshRegistry::upload(
			_renderer._context, _renderer._meshes, _renderer._geometries, _renderer._layouts
		);
	}

	void Renderer::Flush::_uploadVoxels()
	{
		if ( not _fullRefresh && not _hasDirty( _renderer._dirtyRenderer, RendererDirty::VOXELS ) )
		{
			return;
		}

		_renderer._geometries.grid.setVoxelCount( _renderer._voxels.mins.size() );
		_renderer._layouts.voxels.resizeStorage( _renderer._context, _renderer._geometries.grid.voxelCount() );

		_renderer._layouts.voxels.upload<Layout::VOXEL_ATTR::MINS, Vec3f>(
			_renderer._context, Desc::NO_HANDLE, std::span<const Vec3f> { _renderer._voxels.mins }
		);
		_renderer._layouts.voxels.upload<Layout::VOXEL_ATTR::MAXS, Vec3f>(
			_renderer._context, Desc::NO_HANDLE, std::span<const Vec3f> { _renderer._voxels.maxs }
		);

		_updateDrawRanges = true;
	}

	void Renderer::Flush::_uploadCamera()
	{
		if ( not _fullRefresh && not _hasDirty( _renderer._dirtyRenderer, RendererDirty::CAMERA ) )
		{
			return;
		}

		Builder::State::Camera::upload(
			_renderer._context,
			Builder::State::CameraAttribute::build( _renderer._camera, _renderer.width(), _renderer.height() )
		);
		_updateModels = true;
	}

	void Renderer::Flush::_uploadDirtySystems()
	{
		Context::ContextWrapper & context	 = _renderer._context;
		Layouts &				  layouts	 = _renderer._layouts;
		Geometries &			  geometries = _renderer._geometries;

		for ( const auto & [ system, flags ] : _dirtySystems )
		{
			const Cache::System & cache = _renderer._systems.get( system );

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
					geometries.ses.invalidateForRecompute( context, system );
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

				const Geometry::Ribbon::Construction * const construction = _ribbonConstruction( system );
				if ( construction != nullptr )
				{
					Builder::System::ResidueLayout::uploadRepresentations(
						context,
						layouts,
						system,
						Builder::System::ResidueAttribute::buildRepresentations( *construction, atomRepresentations )
					);
				}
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

				const Geometry::Ribbon::Construction * const construction = _ribbonConstruction( system );
				if ( construction != nullptr )
				{
					Builder::System::ResidueLayout::uploadSelection(
						context,
						layouts,
						system,
						Builder::System::ResidueAttribute::buildFlags( *construction, atomFlags )
					);
				}
				_geometryRefreshSystems.insert( system );
			}
		}
	}

	void Renderer::Flush::_refreshSystemGeometries()
	{
		if ( not _geometryVisibilityRefreshed )
		{
			for ( const auto & system : _geometryRefreshSystems )
			{
				Builder::System::Visibility::refreshGeometryVisibility(
					_renderer._context,
					_renderer._systems,
					_renderer._representations,
					_renderer._layouts,
					_renderer._geometries,
					system
				);
			}
		}

		if ( _geometryRefreshSystems.empty() )
		{
			return;
		}

		if ( not _geometryIndexesUploaded )
		{
			_rebuildSystemGeometries();
		}

		_updateDrawRanges	  = true;
		_updateGeometryChunks = true;
		_updateExternalPasses = true;
	}

	void Renderer::Flush::_rebuildSystemGeometries()
	{
		Context::ContextWrapper & context	 = _renderer._context;
		Layouts &				  layouts	 = _renderer._layouts;
		Geometries &			  geometries = _renderer._geometries;

		Builder::System::ResidueLayout::allocateInputs( context, layouts );

		for ( const auto entry : _renderer._systems.entries() )
		{
			const Cache::System & cache = _renderer._systems.get( entry.handle );
			_uploadResidues( entry.handle, cache );
			_uploadResiduePositions( entry.handle, cache.data.trajectory );
		}

		geometries.resizeSystems( context );

		for ( const auto entry : _renderer._systems.entries() )
		{
			geometries.uploadIndexes( context, entry.handle );
		}
	}

	void Renderer::Flush::_uploadAtoms( const Desc::Handle p_system, const Cache::System & p_cache )
	{
		Context::ContextWrapper & context = _renderer._context;
		Layouts &				  layouts = _renderer._layouts;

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

		Context::ContextWrapper & context = _renderer._context;
		Layouts &				  layouts = _renderer._layouts;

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

		Context::ContextWrapper & context = _renderer._context;
		Layouts &				  layouts = _renderer._layouts;

		ResidueLayout::uploadPositions(
			context, layouts, p_system, ResidueAttribute::buildPositions( *construction, p_positions )
		);
		ResidueLayout::uploadDirections(
			context, layouts, p_system, ResidueAttribute::buildDirections( *construction, p_positions )
		);
	}

	const Geometry::Ribbon::Construction * Renderer::Flush::_ribbonConstruction( const Desc::Handle p_system ) const
	{
		const Geometry::Ribbon & ribbons = _renderer._geometries.ribbons;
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
			_renderer._geometries.buildDrawRanges( _renderer._context, _renderer._systems, _renderer._meshes );
		}
		if ( _updateGeometryChunks
			 && Builder::RenderGraphRuntime::syncGeometryChunks( _renderer._graph, _renderer._geometries ) )
		{
			_updateCommandBuffer = true;
		}
		if ( _updateCommandBuffer )
		{
			_renderer._rebuildCommandBuffer();
		}
	}

	void Renderer::Flush::_loadTextures()
	{
		ShadingConfig & shading = _renderer._graphicsConfig.data.shading;

		if ( _hasDirty( _renderer._dirtyRenderer, RendererDirty::ENVIRONMENT )
			 && shading.backgroundMode == E_BACKGROUND_MODE::ENVIRONMENT && shading.environmentPath )
		{
			try
			{
				Builder::PostProcess::Shading::loadEnvironment( _renderer._context, shading );
			}
			catch ( const std::exception & p_e )
			{
				VTX_ERROR( "Environment update failed: {}", p_e.what() );
				shading.environmentPath.reset();
				_updateGraphicsConfig = true;
			}
		}
		if ( _hasDirty( _renderer._dirtyRenderer, RendererDirty::MATERIAL_TEXTURES ) )
		{
			try
			{
				Builder::PostProcess::Shading::loadMaterialTextures( _renderer._context, shading );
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
				_renderer._context, Builder::State::RepresentationAttribute::build( _renderer._representations )
			);
		}
		if ( _updateGraphicsConfig )
		{
			Builder::State::GraphicsConfig::upload( _renderer._context, _renderer._graphicsConfig.data );
		}
		if ( _updateColorLayout )
		{
			Builder::State::ColorLayout::upload(
				_renderer._context, Builder::State::ColorLayoutAttribute::buildLinearPages( _renderer._colorLayout )
			);
		}
		if ( _updateExternalPasses )
		{
			Builder::RenderGraphRuntime::markSESDirty( _renderer._context, _renderer._geometries );
		}
	}

	void Renderer::_clearDirty() noexcept
	{
		_dirtyRenderer = RendererDirty::NONE;
		_dirtySystems.clear();
		_dirtyRepresentations.clear();
		_flushRetried = false;
	}
} // namespace VTX::Renderer
