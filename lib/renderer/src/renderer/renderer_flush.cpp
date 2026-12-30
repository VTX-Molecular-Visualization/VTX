#include "renderer/renderer_flush.hpp"
#include "renderer/builder/mesh_build.hpp"
#include "renderer/builder/post_process/shading.hpp"
#include "renderer/builder/render_graph_build.hpp"
#include "renderer/builder/state/camera.hpp"
#include "renderer/builder/state/graphics_config.hpp"
#include "renderer/builder/state/model.hpp"
#include "renderer/builder/state/palette.hpp"
#include "renderer/builder/state/palette_attribute.hpp"
#include "renderer/builder/state/representation.hpp"
#include "renderer/builder/system/atom_attribute.hpp"
#include "renderer/builder/system/atom_layout.hpp"
#include "renderer/builder/system/registry.hpp"
#include "renderer/builder/system/residue_attribute.hpp"
#include "renderer/builder/system/residue_layout.hpp"
#include "renderer/builder/system/visibility.hpp"
#include <algorithm>
#include <ranges>
#include <util/enum.hpp>
#include <util/exceptions.hpp>
#include <util/logger.hpp>
#include <vector>

namespace VTX::Renderer
{
	namespace
	{
		using RendererDirty = E_RENDERER_DIRTY;
		using SystemDirty	= Source::E_SYSTEM_DIRTY;

		template<typename E>
		bool _hasDirty( const E p_flags, const E p_bit )
		{ return Util::Enum::hasAnyBit( p_flags, p_bit ); }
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
			Builder::State::Model::upload(
				_impl.context, Builder::State::ModelAttribute::build( _impl.camera, _impl.models )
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
		_dirtySystems = _impl.dirtySystems;

		if ( not _impl.removedSystems.empty() )
		{
			for ( const Desc::Handle model : _impl.removedSystems )
			{
				Builder::System::Registry::removeSystemConstruction( _impl.geometries, model );
				_impl.models.erase( model );
			}
			_impl.removedSystems.clear();

			_impl.dirtyRenderer |= RendererDirty::ALL;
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
		std::unordered_map<Desc::Handle, Index> sesOffsets;
		for ( const auto & [ key, system ] : _impl.systems )
		{
			if ( _impl.geometries.ses.built( system.model ) )
			{
				sesOffsets.emplace( system.model, _impl.layouts.atoms.offset( system.model ) );
			}
		}

		Builder::System::Registry::clearSystemRanges( _impl.layouts, _impl.geometries );
		Builder::MeshRegistry::clear( _impl.layouts, _impl.geometries );
		_geometryRefreshSystems.clear();

		for ( const auto & [ key, system ] : _impl.systems )
		{
			Builder::System::Registry::registerSystem(
				_impl.geometries, _impl.layouts, system.model, _systemSource().topology( key )
			);
			_geometryRefreshSystems.insert( key );
		}
		for ( const auto & [ model, offset ] : sesOffsets )
		{
			if ( _impl.layouts.atoms.offset( model ) != offset )
			{
				_impl.geometries.ses.invalidateForRecompute( model );
			}
		}
		for ( const auto & [ key, mesh ] : _impl.meshes )
		{
			Builder::MeshRegistry::registerMesh(
				_impl.geometries, _impl.layouts, mesh.model, _meshSource().mesh( key )
			);
		}
	}

	void Renderer::Flush::_refreshGraph()
	{
		const RendererDirty & dirty = _impl.dirtyRenderer;

		const bool transparencyDirty
			= _hasDirty( dirty, RendererDirty::REPRESENTATIONS )
			  || std::ranges::any_of(
				  _dirtySystems | std::views::values,
				  []( const SystemDirty p_flags )
				  { return _hasDirty( p_flags, SystemDirty::REPRESENTATION | SystemDirty::VISIBILITY ); }
			  );

		if ( _fullRefresh || transparencyDirty || _hasDirty( dirty, RendererDirty::GRAPH ) )
		{
			_graphChanged = _refreshRenderGraph();
			if ( _graphChanged )
			{
				_renderer._rebuildCommandBuffer();
			}
		}

		_updateGraphicsConfig = _fullRefresh || _graphChanged || _hasDirty( dirty, RendererDirty::GRAPHICS_CONFIG );
		_updatePalette		  = _fullRefresh || _graphChanged || _hasDirty( dirty, RendererDirty::PALETTE );
	}

	void Renderer::Flush::_refreshRepresentations()
	{
		_updateRepresentations = _fullRefresh || _hasDirty( _impl.dirtyRenderer, RendererDirty::REPRESENTATIONS );

		if ( _updateRepresentations )
		{
			for ( const auto & [ key, system ] : _impl.systems )
			{
				_dirtySystems[ key ] |= SystemDirty::REPRESENTATION;
			}
		}
	}

	void Renderer::Flush::_uploadResources()
	{
		Builder::System::AtomLayout::allocateInputs( _impl.context, _impl.layouts );

		for ( const auto & [ key, system ] : _impl.systems )
		{
			_uploadAtoms( key, system.model );
		}

		_refreshGeometryVisibilities();
		_geometryVisibilityRefreshed = true;

		_rebuildSystemGeometries();
		_geometryIndexesUploaded = true;

		Builder::MeshRegistry::allocateInputs( _impl.context, _impl.geometries, _impl.layouts );
		for ( const auto & [ key, mesh ] : _impl.meshes )
		{
			Builder::MeshRegistry::upload(
				_impl.context, _impl.geometries, _impl.layouts, mesh.model, _meshSource().mesh( key )
			);
		}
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
			_impl.context, Builder::State::CameraAttribute::build( _impl.camera, _impl.width, _impl.height )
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
			const Source::System & source = _systemSource();
			const Desc::Handle	   model  = _model( system );

			if ( _hasDirty( flags, SystemDirty::TRANSFORM ) )
			{
				_updateModels = true;
			}
			if ( _hasDirty( flags, SystemDirty::TRAJECTORY ) )
			{
				source.visitPositions(
					system,
					[ & ]( const std::span<const Vec3f> p_positions )
					{
						Builder::System::AtomLayout::uploadPositions( context, layouts, model, p_positions );
						_uploadResiduePositions( model, p_positions );
					}
				);
				if ( geometries.ses.built( model ) )
				{
					geometries.ses.invalidateForRecompute( model );
					_geometryRefreshSystems.insert( system );
				}
			}
			if ( _hasDirty( flags, SystemDirty::COLOR ) )
			{
				Builder::System::AtomLayout::uploadColors(
					context, layouts, model, Builder::System::AtomAttribute::buildColors( source, system )
				);
				_uploadResidues( system, model );
			}
			if ( _hasDirty( flags, SystemDirty::REPRESENTATION ) )
			{
				const std::vector<RepresentationIndex> atomRepresentations
					= Builder::System::AtomAttribute::buildRepresentations( source, system, _impl.representations );
				Builder::System::AtomLayout::uploadRepresentations( context, layouts, model, atomRepresentations );
				_geometryRefreshSystems.insert( system );
			}
			if ( _hasDirty( flags, SystemDirty::VISIBILITY ) )
			{
				_geometryRefreshSystems.insert( system );
			}
			if ( _hasDirty( flags, SystemDirty::SELECTION ) )
			{
				const std::vector<Layout::Flag> atomFlags
					= Builder::System::AtomAttribute::buildFlags( source, system );
				Builder::System::AtomLayout::uploadSelection( context, layouts, model, atomFlags );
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
		for ( const Source::Key system : _geometryRefreshSystems )
		{
			_refreshGeometryVisibility( system );
		}

		std::vector<Desc::Handle> lostSystems = _impl.geometries.ses.takeLostSystems();
		while ( not lostSystems.empty() )
		{
			for ( const Desc::Handle model : lostSystems )
			{
				const Source::Key system = _impl.models.key( model );
				_impl.geometries.ses.invalidateForRecompute( model );
				_geometryRefreshSystems.insert( system );
				_refreshGeometryVisibility( system );
			}
			lostSystems = _impl.geometries.ses.takeLostSystems();
		}
	}

	void Renderer::Flush::_refreshGeometryVisibility( const Source::Key p_system )
	{
		Builder::System::Visibility::refreshGeometryVisibility(
			_impl.context,
			_systemSource(),
			p_system,
			_model( p_system ),
			_impl.representations,
			_impl.layouts,
			_impl.geometries
		);
	}

	void Renderer::Flush::_rebuildSystemGeometries()
	{
		Context::ContextWrapper & context	 = _impl.context;
		Layouts &				  layouts	 = _impl.layouts;
		Geometries &			  geometries = _impl.geometries;

		Builder::System::ResidueLayout::allocateInputs( context, layouts );

		for ( const auto & [ key, system ] : _impl.systems )
		{
			_uploadResidues( key, system.model );
			_systemSource().visitPositions(
				key,
				[ this, model = system.model ]( const std::span<const Vec3f> p_positions )
				{ _uploadResiduePositions( model, p_positions ); }
			);
		}

		geometries.resizeSystems( context );

		for ( const auto & [ key, system ] : _impl.systems )
		{
			geometries.uploadIndexes( context, system.model );
		}
	}

	void Renderer::Flush::_uploadAtoms( const Source::Key p_system, const Desc::Handle p_model )
	{
		using Builder::System::AtomAttribute;
		using Builder::System::AtomLayout;

		Context::ContextWrapper & context = _impl.context;
		Layouts &				  layouts = _impl.layouts;
		const Source::System &	  source  = _systemSource();

		AtomLayout::uploadSymbols( context, layouts, p_model, source.topology( p_system ).atomSymbols );
		AtomLayout::uploadIds( context, layouts, p_model, source.atomUids( p_system ).toStdVector() );
		source.visitPositions(
			p_system,
			[ & ]( const std::span<const Vec3f> p_positions )
			{ AtomLayout::uploadPositions( context, layouts, p_model, p_positions ); }
		);
		AtomLayout::uploadColors( context, layouts, p_model, AtomAttribute::buildColors( source, p_system ) );
		AtomLayout::uploadRepresentations(
			context, layouts, p_model, AtomAttribute::buildRepresentations( source, p_system, _impl.representations )
		);
		AtomLayout::uploadSelection( context, layouts, p_model, AtomAttribute::buildFlags( source, p_system ) );
	}

	void Renderer::Flush::_uploadResidues( const Source::Key p_system, const Desc::Handle p_model )
	{
		using Builder::System::AtomAttribute;
		using Builder::System::ResidueAttribute;
		using Builder::System::ResidueLayout;

		const Geometry::Ribbon::Construction * const construction = _ribbonConstruction( p_model );
		if ( construction == nullptr )
		{
			return;
		}

		Context::ContextWrapper & context = _impl.context;
		Layouts &				  layouts = _impl.layouts;
		const Source::System &	  source  = _systemSource();

		ResidueLayout::uploadIds(
			context, layouts, p_model, ResidueAttribute::buildIds( source.residueUids( p_system ), *construction )
		);
		ResidueLayout::uploadTypes(
			context, layouts, p_model, ResidueAttribute::buildTypes( source.topology( p_system ), *construction )
		);
		ResidueLayout::uploadColors(
			context, layouts, p_model, ResidueAttribute::buildColors( source, p_system, *construction )
		);
		ResidueLayout::uploadRepresentations(
			context,
			layouts,
			p_model,
			ResidueAttribute::buildRepresentations(
				*construction, AtomAttribute::buildRepresentations( source, p_system, _impl.representations )
			)
		);
		ResidueLayout::uploadSelection(
			context,
			layouts,
			p_model,
			ResidueAttribute::buildFlags( *construction, AtomAttribute::buildFlags( source, p_system ) )
		);
	}

	void Renderer::Flush::_uploadResiduePositions( const Desc::Handle p_model, std::span<const Vec3f> p_positions )
	{
		using Builder::System::ResidueAttribute;
		using Builder::System::ResidueLayout;

		const Geometry::Ribbon::Construction * const construction = _ribbonConstruction( p_model );
		if ( construction == nullptr )
		{
			return;
		}

		Context::ContextWrapper & context = _impl.context;
		Layouts &				  layouts = _impl.layouts;

		ResidueLayout::uploadPositions(
			context, layouts, p_model, ResidueAttribute::buildPositions( *construction, p_positions )
		);
		ResidueLayout::uploadDirections(
			context, layouts, p_model, ResidueAttribute::buildDirections( *construction, p_positions )
		);
	}

	const Geometry::Ribbon::Construction * Renderer::Flush::_ribbonConstruction( const Desc::Handle p_model ) const
	{
		const Geometry::Ribbon & ribbons = _impl.geometries.ribbons;
		if ( ribbons.empty( p_model ) )
		{
			return nullptr;
		}

		return &ribbons.construction( p_model );
	}

	Desc::Handle Renderer::Flush::_model( const Source::Key p_system ) const
	{
		const auto it = _impl.systems.find( p_system );
		assert( it != _impl.systems.end() );

		return it->second.model;
	}

	const Source::System & Renderer::Flush::_systemSource() const
	{
		if ( _impl.systemSource == nullptr )
		{
			throw GraphicException( "No system source set." );
		}

		return *_impl.systemSource;
	}

	const Source::Mesh & Renderer::Flush::_meshSource() const
	{
		if ( _impl.meshSource == nullptr )
		{
			throw GraphicException( "No mesh source set." );
		}

		return *_impl.meshSource;
	}

	bool Renderer::Flush::_refreshRenderGraph()
	{
		Cache::Transparency transparency;
		for ( const auto & [ key, system ] : _impl.systems )
		{
			const Util::Math::BitSet & visibility = _systemSource().visibility( key );
			_systemSource().forEachRepresentationRange(
				key,
				[ & ]( const Source::Key p_preset, const Core::Struct::IndexRangeList & p_ranges )
				{
					if ( visibility.any( p_ranges ) )
					{
						transparency |= _impl.representations.get( p_preset ).transparency;
					}
				}
			);
		}

		return Builder::RenderGraphRuntime::refreshGraph(
			_impl.graphicsConfig, transparency, _impl.config, _impl.graph, _impl.queue, _impl.layouts, _impl.geometries
		);
	}

	void Renderer::Flush::_refreshDrawCommands()
	{
		if ( _updateDrawRanges )
		{
			_impl.geometries.buildDrawRanges( _impl.context );
		}
		if ( _updateCommandBuffer )
		{
			_renderer._rebuildCommandBuffer();
		}
	}

	void Renderer::Flush::_loadTextures()
	{
		Config::Shading & shading = _impl.graphicsConfig.shading;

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
			Builder::State::GraphicsConfig::upload( _impl.context, _impl.graphicsConfig );
		}
		if ( _updatePalette )
		{
			Builder::State::Palette::upload(
				_impl.context, Builder::State::PaletteAttribute::buildLinearPages( _impl.palette )
			);
		}
	}

	void Renderer::_clearDirty() noexcept
	{
		_impl->dirtyRenderer = RendererDirty::NONE;
		_impl->dirtySystems.clear();
		_impl->removedSystems.clear();
		_impl->flushRetried = false;
	}
} // namespace VTX::Renderer
