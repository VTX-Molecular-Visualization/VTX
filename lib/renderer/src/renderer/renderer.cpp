#include "renderer/renderer.hpp"
#include "renderer/builder/mesh_build.hpp"
#include "renderer/builder/model_build.hpp"
#include "renderer/builder/render_graph_build.hpp"
#include "renderer/builder/system_build.hpp"
#include <unordered_map>
#include <util/chrono.hpp>
#include <util/enum.hpp>
#include <util/exceptions.hpp>
#include <vector>

namespace VTX::Renderer
{
	Renderer::Renderer( const size_t p_width, const size_t p_height ) : _width( p_width ), _height( p_height ) {}

	void Renderer::setDefault()
	{
		const Util::ScopedChrono timer( "[RENDERER] setDefault" );

		_context.setNull();
		try
		{
			Builder::RenderGraphRuntime::rebuildCommandBuffer(
				_context,
				_queue,
				_graph.getResources(),
				reinterpret_cast<uintptr_t>( &Renderer::_executeSESExternalPass ),
				reinterpret_cast<uintptr_t>( this )
			);
		}
		catch ( const std::exception & p_e )
		{
			VTX_ERROR( "{}", p_e.what() );
			VTX_ERROR( "Can not build default backend" );
		}
	}

	FilePath Renderer::getShadersDir( const FilePath & p_applicationDir ) { return p_applicationDir / "shaders"; }

	void Renderer::setOpenGL( const Desc::HeadlessContextInfo & p_contextInfo, const FilePath & p_applicationDir )
	{
		const Util::ScopedChrono timer( "[RENDERER] setOpenGL46 / headless context" );

		_context.setOpenGL( _width, _height, p_contextInfo, getShadersDir( p_applicationDir ) );
		_onOpenGLSet();
	}

	void Renderer::setOpenGL( const Desc::ExternalContextInfo & p_contextInfo, const FilePath & p_applicationDir )
	{
		const Util::ScopedChrono timer( "[RENDERER] setOpenGL46 / external context" );

		_context.setOpenGL( _width, _height, p_contextInfo, getShadersDir( p_applicationDir ) );
		_onOpenGLSet();
	}

	void Renderer::_onOpenGLSet()
	{
		try
		{
			Builder::RenderGraphRuntime::rebuildCommandBuffer(
				_context,
				_queue,
				_graph.getResources(),
				reinterpret_cast<uintptr_t>( &Renderer::_executeSESExternalPass ),
				reinterpret_cast<uintptr_t>( this )
			);
			_markDirty( Cache::E_RENDERER_DIRTY::ENVIRONMENT );
			_context.fillInfos( _infos );
			if ( onReady )
			{
				onReady( _infos );
			}
		}
		catch ( const std::exception & p_e )
		{
			VTX_ERROR( "{}", p_e.what() );
			VTX_ERROR( "Can not build openGL 4.6 backend" );
			setDefault();
		}
	}

	void Renderer::setDefaultFramebuffer( const uint32_t p_id )
	{
		_context.setDefaultFramebuffer( p_id );
		_markDirty( Cache::E_RENDERER_DIRTY::COMMAND_BUFFER | Cache::E_RENDERER_DIRTY::NEED_UPDATE );
	}

	void Renderer::resize( const size_t p_width, const size_t p_height )
	{
		const Util::ScopedChrono timer( "[RENDERER] resize" );

		const size_t maxSize = _infos.maxTextureSize;
		if ( maxSize != 0 && ( p_width > maxSize || p_height > maxSize ) )
		{
			throw GraphicException(
				"Resolution {}x{} exceeds the maximum texture size {}.", p_width, p_height, maxSize
			);
		}

		VTX_TRACE( "Resizing renderer to {}x{}", p_width, p_height );

		_width	= p_width;
		_height = p_height;

		_context.resize(
			static_cast<uint32_t>( p_width ),
			static_cast<uint32_t>( p_height ),
			_graph.getPasses(),
			_graph.getResources().textures
		);
		_markDirty(
			Cache::E_RENDERER_DIRTY::COMMAND_BUFFER | Cache::E_RENDERER_DIRTY::CAMERA
			| Cache::E_RENDERER_DIRTY::NEED_UPDATE
		);
	}

	void Renderer::clear()
	{
		_context.clear();
		_graph.clear();
		_voxels		   = {};
		_dirtyRenderer = Cache::E_RENDERER_DIRTY::NONE;
		_dirtySystems.clear();
		_dirtyRepresentations.clear();
		_flushRetried = false;
	}

	bool Renderer::render( const float p_deltaTime, const float p_elapsedTime ) noexcept
	try
	{
		const bool hasDirty = _dirtyRenderer != Cache::E_RENDERER_DIRTY::NONE || not _dirtySystems.empty()
							  || not _dirtyRepresentations.empty();
		const auto recoverFromFlushFailure = [ this ]()
		{
			if ( not _flushRetried )
			{
				_flushRetried = true;
				_markDirty( Cache::E_RENDERER_DIRTY::ALL );
				_onPending();
				VTX_WARNING( "Renderer update will be retried with a full refresh" );
				return;
			}

			_flushRetried = false;
			setDefault();
			_dirtyRenderer = Cache::E_RENDERER_DIRTY::NONE;
			_dirtySystems.clear();
			_dirtyRepresentations.clear();
		};

		if ( hasDirty )
		{
			try
			{
				_flushDirty();
				_flushRetried = false;
			}
			catch ( const std::exception & p_e )
			{
				VTX_ERROR( "Renderer update failed: {}", p_e.what() );
				recoverFromFlushFailure();
				return false;
			}
			catch ( ... )
			{
				VTX_ERROR( "Unknown renderer update failure" );
				recoverFromFlushFailure();
				return false;
			}
		}

		if ( hasDirty || _forceUpdate )
		{
			_render( p_deltaTime, p_elapsedTime );
			if ( _forceUpdate )
			{
				_markDirty( Cache::E_RENDERER_DIRTY::NEED_UPDATE );
			}
			return true;
		}

		return false;
	}
	catch ( ... )
	{
		VTX_ERROR( "Renderer execution or recovery failed" );
		return false;
	}

	std::vector<std::byte> Renderer::snapshot(
		const std::optional<Util::Resolution> & p_resolution,
		const std::optional<float>				p_backgroundOpacity
	)
	{
		const Util::ScopedChrono timer( "[RENDERER] snapshot" );

		const size_t				currentWidth		  = width();
		const size_t				currentHeight		  = height();
		const Cache::Camera			currentCamera		  = _camera;
		const Cache::GraphicsConfig currentGraphicsConfig = _graphicsConfig;

		const auto snapshotOffscreen = [ this ]()
		{
			_context.setRenderTarget( Desc::E_RENDER_TARGET::OFFSCREEN );
			_markDirty( Cache::E_RENDERER_DIRTY::COMMAND_BUFFER );
			_flushDirty();
			_render( 0.f, 0.f );

			// TODO: get last pass instead of hardcoding post-process output.
			return _context.getTextureData( "FXAA", Desc::E_FORMAT::RGBA8UI );
		};

		const auto restoreScreenRenderTarget = [ this ]()
		{
			_context.setRenderTarget( Desc::E_RENDER_TARGET::SCREEN );
			_markDirty( Cache::E_RENDERER_DIRTY::COMMAND_BUFFER );
			_flushDirty();
			_render( 0.f, 0.f );
		};

		const auto restoreCurrentState = [ this, currentWidth, currentHeight, currentCamera ]()
		{
			_camera = currentCamera;
			resize( currentWidth, currentHeight );
		};

		const auto restoreGraphicsConfig = [ this, currentGraphicsConfig ]()
		{
			_graphicsConfig = currentGraphicsConfig;
			_markDirty( Cache::E_RENDERER_DIRTY::GRAPHICS_CONFIG );
		};

		if ( p_backgroundOpacity.has_value() )
		{
			_graphicsConfig.data.shading.colorBackground.a() = *p_backgroundOpacity;
			_markDirty( Cache::E_RENDERER_DIRTY::GRAPHICS_CONFIG );
		}

		const bool hasTargetSize = p_resolution.has_value()
								   && ( p_resolution->width != currentWidth || p_resolution->height != currentHeight );

		try
		{
			if ( not hasTargetSize )
			{
				std::vector<std::byte> data = snapshotOffscreen();
				if ( p_backgroundOpacity.has_value() )
				{
					restoreGraphicsConfig();
				}
				restoreScreenRenderTarget();

				return data;
			}

			resize( p_resolution->width, p_resolution->height );
			_camera.camera.screenWidth	= p_resolution->width;
			_camera.camera.screenHeight = p_resolution->height;
			_camera.matProj				= _camera.camera.computeProjectionMatrix( _camera.position );
			_markDirty( Cache::E_RENDERER_DIRTY::CAMERA );

			std::vector<std::byte> data = snapshotOffscreen();
			restoreCurrentState();
			if ( p_backgroundOpacity.has_value() )
			{
				restoreGraphicsConfig();
			}
			restoreScreenRenderTarget();

			return data;
		}
		catch ( ... )
		{
			try
			{
				if ( hasTargetSize )
				{
					restoreCurrentState();
				}
				if ( p_backgroundOpacity.has_value() )
				{
					restoreGraphicsConfig();
				}
				restoreScreenRenderTarget();
			}
			catch ( const std::exception & p_e )
			{
				VTX_ERROR( "Snapshot state restoration failed: {}", p_e.what() );
			}
			catch ( ... )
			{
				VTX_ERROR( "Snapshot state restoration failed: unknown exception" );
			}
			throw;
		}
	}

	Vec2i Renderer::getPickedIds( const size_t p_x, const size_t p_y ) const
	{
		std::vector<std::byte> data = _context.getTextureData( "Picking", {}, p_x, _height - p_y );

		assert( data.size() == sizeof( Vec2i ) );

		Vec2i v;
		std::memcpy( &v, data.data(), sizeof( Vec2i ) );

		return v;
	}

	const StructInfos & Renderer::getInfos( const bool p_refresh )
	{
		if ( not p_refresh )
		{
			return _infos;
		}

		_context.fillInfos( _infos );

		return _infos;
	}

	void Renderer::_flushDirty()
	{
		using RendererDirty		  = Cache::E_RENDERER_DIRTY;
		using RepresentationDirty = Cache::E_REPRESENTATION_DIRTY;
		using SystemDirty		  = Cache::E_SYSTEM_DIRTY;

		auto hasDirty = []( const auto p_flags, const auto p_bit ) { return Util::Enum::hasAnyBit( p_flags, p_bit ); };

		std::unordered_map<Desc::Handle, SystemDirty>		  dirtySystems;
		std::unordered_map<Desc::Handle, RepresentationDirty> dirtyRepresentations;
		std::unordered_set<Desc::Handle>					  geometryRefreshSystems;
		std::vector<Desc::Handle>							  deletingSystems;
		for ( const DirtySystem & dirty : _dirtySystems )
		{
			if ( not _systems.contains( dirty.handle ) )
			{
				continue;
			}

			dirtySystems[ dirty.handle ] |= dirty.flags;
		}

		for ( const auto & [ system, flags ] : dirtySystems )
		{
			if ( hasDirty( flags, SystemDirty::DELETING ) )
			{
				deletingSystems.emplace_back( system );
			}
		}

		if ( not deletingSystems.empty() )
		{
			for ( const Desc::Handle system : deletingSystems )
			{
				Builder::SystemRegistry::removeSystemConstruction( _context, _geometries, system );
				_systems.erase( system );
				dirtySystems.erase( system );
			}
			std::erase_if(
				_dirtySystems,
				[ this ]( const DirtySystem & p_dirty ) { return not _systems.contains( p_dirty.handle ); }
			);

			_dirtyRenderer |= RendererDirty::ALL;
		}
		for ( const DirtyRepresentation & dirty : _dirtyRepresentations )
		{
			if ( not _representations.contains( dirty.handle ) )
			{
				continue;
			}

			dirtyRepresentations[ dirty.handle ] |= dirty.flags;
		}

		for ( const auto & [ system, flags ] : dirtySystems )
		{
			if ( hasDirty( flags, SystemDirty::STRUCTURE ) )
			{
				_dirtyRenderer |= RendererDirty::ALL;
				break;
			}
		}

		const bool fullRefresh				   = Util::Enum::hasAllBits( _dirtyRenderer, RendererDirty::ALL );
		bool	   geometryVisibilityRefreshed = false;
		bool	   geometryIndexesUploaded	   = false;
		if ( fullRefresh )
		{
			Builder::SystemRegistry::clearSystemRanges( _layouts, _geometries, geometryRefreshSystems );
			Builder::MeshRegistry::clear( _layouts, _geometries );

			for ( const auto entry : _systems.entries() )
			{
				Builder::SystemRegistry::registerSystem( _systems, _geometries, _layouts, entry.handle );
				geometryRefreshSystems.insert( entry.handle );
			}
			for ( const auto entry : _meshes.entries() )
			{
				Builder::MeshRegistry::registerMesh( _meshes, _geometries, _layouts, entry.handle );
			}
		}

		bool graphChanged = false;
		if ( fullRefresh || hasDirty( _dirtyRenderer, RendererDirty::GRAPH ) )
		{
			graphChanged = Builder::RenderGraphRuntime::refreshGraph(
				_graphicsConfig.data, _config, _graph, _queue, _layouts, _geometries
			);
			if ( graphChanged )
			{
				Builder::RenderGraphRuntime::rebuildCommandBuffer(
					_context,
					_queue,
					_graph.getResources(),
					reinterpret_cast<uintptr_t>( &Renderer::_executeSESExternalPass ),
					reinterpret_cast<uintptr_t>( this )
				);
			}
		}
		bool updateGraphicsConfig
			= fullRefresh || graphChanged || hasDirty( _dirtyRenderer, RendererDirty::GRAPHICS_CONFIG );
		const bool updateColorLayout
			= fullRefresh || graphChanged || hasDirty( _dirtyRenderer, RendererDirty::COLOR_LAYOUT );
		if ( fullRefresh )
		{
			dirtyRepresentations.clear();
			for ( const auto entry : _representations.entries() )
			{
				dirtyRepresentations.emplace( entry.handle, RepresentationDirty::ALL );
			}
		}
		const bool updateRepresentations = fullRefresh || hasDirty( _dirtyRenderer, RendererDirty::REPRESENTATIONS )
										   || not dirtyRepresentations.empty();

		if ( not dirtyRepresentations.empty() )
		{
			for ( const auto & [ representation, flags ] : dirtyRepresentations )
			{
				Builder::RepresentationState::refreshCache( _representations.get( representation ) );
			}
		}

		if ( updateRepresentations )
		{
			for ( const auto entry : _systems.entries() )
			{
				dirtySystems[ entry.handle ] |= SystemDirty::REPRESENTATION;
			}
		}
		if ( fullRefresh )
		{
			Builder::AtomLayout::allocateInputs( _context, _layouts );

			for ( const auto entry : _systems.entries() )
			{
				const Desc::Handle system = entry.handle;
				Builder::AtomLayout::uploadInput( _context, _systems, _layouts, system, geometryRefreshSystems );
				Builder::SystemVisibility::uploadInput( _systems, system, geometryRefreshSystems );
			}

			for ( const auto & system : geometryRefreshSystems )
			{
				Builder::SystemVisibility::refreshGeometryVisibility(
					_context, _systems, _representations, _layouts, _geometries, system
				);
			}
			geometryVisibilityRefreshed = true;

			Builder::ResidueLayout::allocateInputs( _context, _layouts );

			for ( const auto entry : _systems.entries() )
			{
				const Desc::Handle system = entry.handle;
				Builder::ResidueLayout::uploadInput( _context, _layouts, _geometries, system, _systems.get( system ) );
				Builder::RibbonGeometry::uploadPositions(
					_context, _layouts, _geometries, system, _systems.get( system ).data.trajectory
				);
			}

			Builder::GeometryBuffers::allocateOutputs( _context, _geometries );

			for ( const auto entry : _systems.entries() )
			{
				const Desc::Handle system = entry.handle;
				Builder::RibbonGeometry::writeOutput( _context, _geometries, system );
				Builder::GeometryBuffers::writeOutput( _context, _geometries, system );
			}

			for ( const auto & system : geometryRefreshSystems )
			{
				_geometries.uploadIndexes( _context, system );
			}
			geometryIndexesUploaded = true;

			Builder::MeshRegistry::upload( _context, _meshes, _geometries, _layouts );

			Builder::Models::upload( _context, _camera, _systems, _meshes );
		}

		bool updateModels		  = fullRefresh;
		bool updateDrawRanges	  = fullRefresh || hasDirty( _dirtyRenderer, RendererDirty::DRAW_RANGES );
		bool updateGeometryChunks = fullRefresh || hasDirty( _dirtyRenderer, RendererDirty::GEOMETRY_CHUNKS );
		bool updateExternalPasses = fullRefresh || hasDirty( _dirtyRenderer, RendererDirty::EXTERNAL_PASSES );
		bool updateCommandBuffer  = fullRefresh || hasDirty( _dirtyRenderer, RendererDirty::COMMAND_BUFFER );
		if ( fullRefresh || hasDirty( _dirtyRenderer, RendererDirty::VOXELS ) )
		{
			_geometries.grid.setVoxelCount( _voxels.mins.size() );
			_layouts.voxels.resizeStorage( _context, _geometries.grid.voxelCount() );

			_layouts.voxels.upload<Layout::VOXEL_ATTR::MINS, Vec3f>(
				_context, Desc::NO_HANDLE, std::span<const Vec3f> { _voxels.mins }
			);
			_layouts.voxels.upload<Layout::VOXEL_ATTR::MAXS, Vec3f>(
				_context, Desc::NO_HANDLE, std::span<const Vec3f> { _voxels.maxs }
			);

			updateDrawRanges = true;
		}
		if ( fullRefresh || hasDirty( _dirtyRenderer, RendererDirty::CAMERA ) )
		{
			Builder::CameraState::upload( _context, _camera, width(), height() );
			updateModels = true;
		}
		if ( hasDirty( _dirtyRenderer, RendererDirty::MODELS ) )
		{
			updateModels = true;
		}

		if ( not fullRefresh )
		{
			for ( const auto & [ system, flags ] : dirtySystems )
			{
				const Cache::System & cache = _systems.get( system );

				if ( hasDirty( flags, SystemDirty::TRANSFORM ) )
				{
					updateModels = true;
				}
				if ( hasDirty( flags, SystemDirty::TRAJECTORY ) )
				{
					Builder::AtomLayout::uploadPositions( _context, _systems, _layouts, system, cache.data.trajectory );
					Builder::RibbonGeometry::uploadPositions(
						_context, _layouts, _geometries, system, cache.data.trajectory
					);
					if ( _geometries.ses.built( system ) )
					{
						_geometries.ses.invalidateForRecompute( _context, system );
						geometryRefreshSystems.insert( system );
					}
				}
				if ( hasDirty( flags, SystemDirty::COLOR ) )
				{
					Builder::AtomLayout::refreshColors( _context, _systems, _layouts, system );
					Builder::ResidueLayout::uploadInput( _context, _layouts, _geometries, system, cache );
				}
				if ( hasDirty( flags, SystemDirty::REPRESENTATION ) )
				{
					const std::vector<RepresentationIndex> atomRepresentations
						= Builder::AtomLayout::buildAtomRepresentations( cache );
					Builder::AtomLayout::uploadRepresentations(
						_context, _layouts, system, atomRepresentations, geometryRefreshSystems
					);
					Builder::ResidueLayout::uploadRepresentations(
						_context, _layouts, _geometries, system, atomRepresentations
					);
					geometryRefreshSystems.insert( system );
				}
				if ( hasDirty( flags, SystemDirty::VISIBILITY ) )
				{
					Builder::SystemVisibility::uploadVisibility( _systems, geometryRefreshSystems, system );
					geometryRefreshSystems.insert( system );
				}
				if ( hasDirty( flags, SystemDirty::SELECTION ) )
				{
					const std::vector<Flag> atomFlags = Builder::AtomLayout::buildAtomFlags( cache );
					Builder::AtomLayout::uploadSelection( _context, _layouts, system, atomFlags );
					Builder::ResidueLayout::uploadSelection( _context, _layouts, _geometries, system, atomFlags );
					geometryRefreshSystems.insert( system );
				}
			}
		}

		if ( updateModels )
		{
			Builder::Models::upload( _context, _camera, _systems, _meshes );
		}

		if ( not geometryVisibilityRefreshed )
		{
			for ( const auto & system : geometryRefreshSystems )
			{
				Builder::SystemVisibility::refreshGeometryVisibility(
					_context, _systems, _representations, _layouts, _geometries, system
				);
			}
		}
		if ( not geometryIndexesUploaded )
		{
			if ( not geometryRefreshSystems.empty() )
			{
				Builder::ResidueLayout::allocateInputs( _context, _layouts );

				for ( const auto entry : _systems.entries() )
				{
					const Desc::Handle system = entry.handle;
					Builder::ResidueLayout::uploadInput(
						_context, _layouts, _geometries, system, _systems.get( system )
					);
					Builder::RibbonGeometry::uploadPositions(
						_context, _layouts, _geometries, system, _systems.get( system ).data.trajectory
					);
				}

				Builder::GeometryBuffers::allocateOutputs( _context, _geometries );

				for ( const auto entry : _systems.entries() )
				{
					const Desc::Handle system = entry.handle;
					Builder::RibbonGeometry::writeOutput( _context, _geometries, system );
					Builder::GeometryBuffers::writeOutput( _context, _geometries, system );
					_geometries.uploadIndexes( _context, system );
				}
			}
		}

		if ( not geometryRefreshSystems.empty() )
		{
			updateDrawRanges	 = true;
			updateGeometryChunks = true;
			updateExternalPasses = true;
		}

		if ( updateDrawRanges )
		{
			_geometries.buildDrawRanges( _context, _systems, _meshes );
		}
		if ( updateGeometryChunks && Builder::RenderGraphRuntime::syncGeometryChunks( _graph, _geometries ) )
		{
			updateCommandBuffer = true;
		}
		if ( updateCommandBuffer )
		{
			Builder::RenderGraphRuntime::rebuildCommandBuffer(
				_context,
				_queue,
				_graph.getResources(),
				reinterpret_cast<uintptr_t>( &Renderer::_executeSESExternalPass ),
				reinterpret_cast<uintptr_t>( this )
			);
		}
		if ( hasDirty( _dirtyRenderer, RendererDirty::ENVIRONMENT )
			 && _graphicsConfig.data.shading.backgroundMode == E_BACKGROUND_MODE::ENVIRONMENT
			 && _graphicsConfig.data.shading.environmentPath )
		{
			try
			{
				Builder::PostProcess::Shading::loadEnvironment( _context, _graphicsConfig.data.shading );
			}
			catch ( const std::exception & p_e )
			{
				VTX_ERROR( "Environment update failed: {}", p_e.what() );
				_graphicsConfig.data.shading.environmentPath.reset();
				updateGraphicsConfig = true;
			}
		}
		if ( hasDirty( _dirtyRenderer, RendererDirty::MATERIAL_TEXTURES ) )
		{
			try
			{
				Builder::PostProcess::Shading::loadMaterialTextures( _context, _graphicsConfig.data.shading );
			}
			catch ( const std::exception & p_e )
			{
				VTX_ERROR( "Material textures update failed: {}", p_e.what() );
				Material & material = _graphicsConfig.data.shading.material;
				material.albedoTexture.reset();
				material.normalTexture.reset();
				material.metallicTexture.reset();
				material.roughnessTexture.reset();
				material.ambientOcclusionTexture.reset();
				material.emissiveTexture.reset();
				updateGraphicsConfig = true;
			}
		}
		if ( updateRepresentations )
		{
			Builder::RepresentationState::upload( _context, _representations );
		}
		if ( updateGraphicsConfig )
		{
			Builder::GraphicsConfigState::upload( _context, _graphicsConfig.data );
		}
		if ( updateColorLayout )
		{
			Builder::ColorLayoutState::upload( _context, _colorLayout );
		}
		if ( updateExternalPasses )
		{
			Builder::RenderGraphRuntime::markSESDirty( _context, _geometries );
		}

		_dirtyRenderer = RendererDirty::NONE;
		_dirtySystems.clear();
		_dirtyRepresentations.clear();
		_flushRetried = false;
	}

	void Renderer::_executeSESExternalPass( const uintptr_t p_context )
	{
		auto * const renderer = reinterpret_cast<Renderer *>( p_context );
		if ( renderer == nullptr )
		{
			return;
		}

		try
		{
			renderer->_geometries.ses.compute( renderer->_context );
		}
		catch ( const std::exception & p_e )
		{
			VTX_ERROR( "SES external pass failed: {}", p_e.what() );
		}
	}

	void Renderer::setCamera(
		const Camera & p_camera,
		const Vec3f &  p_position,
		const Mat4f &  p_matView,
		const Mat4f &  p_matProj
	)
	{
		_camera = { p_camera, p_position, p_matView, p_matProj };
		_markDirty( Cache::E_RENDERER_DIRTY::CAMERA );
	}

	void Renderer::setGraphicsConfig( const GraphicsConfig & p_config )
	{
		const ShadingConfig & currentShading = _graphicsConfig.data.shading;
		const bool environmentChanged = currentShading.environmentPath != p_config.shading.environmentPath
										|| currentShading.backgroundMode != p_config.shading.backgroundMode
										|| currentShading.environmentFaceSize != p_config.shading.environmentFaceSize;
		const Material & currentMaterial = currentShading.material;
		const Material & material		 = p_config.shading.material;
		const bool		 materialTexturesChanged
			= currentMaterial.albedoTexture != material.albedoTexture
			  || currentMaterial.normalTexture != material.normalTexture
			  || currentMaterial.metallicTexture != material.metallicTexture
			  || currentMaterial.roughnessTexture != material.roughnessTexture
			  || currentMaterial.ambientOcclusionTexture != material.ambientOcclusionTexture
			  || currentMaterial.emissiveTexture != material.emissiveTexture;
		const Builder::PipelineConfig pipelineConfig = Builder::RenderGraphRuntime::pipelineConfig( p_config );
		const bool					  graphReady	 = _config.has_value();
		const bool					  graphChanged	 = not graphReady || *_config != pipelineConfig;

		_graphicsConfig.data = p_config;
		_markDirty( Cache::E_RENDERER_DIRTY::GRAPHICS_CONFIG );
		if ( graphChanged )
		{
			_markDirty( Cache::E_RENDERER_DIRTY::GRAPH | Cache::E_RENDERER_DIRTY::COMMAND_BUFFER );
		}
		if ( environmentChanged )
		{
			_markDirty( Cache::E_RENDERER_DIRTY::ENVIRONMENT );
		}
		if ( materialTexturesChanged )
		{
			_markDirty( Cache::E_RENDERER_DIRTY::MATERIAL_TEXTURES );
		}
	}

	void Renderer::setColorLayout( const Color::Layout & p_layout )
	{
		_colorLayout.data = p_layout;
		_markDirty( Cache::E_RENDERER_DIRTY::COLOR_LAYOUT );
	}

	void Renderer::setGradientLayouts( const Color::GradientLayoutArray & p_layouts )
	{
		_colorLayout.gradients = p_layouts;
		_markDirty( Cache::E_RENDERER_DIRTY::COLOR_LAYOUT );
	}

	Desc::Handle Renderer::addRepresentation( const Representation & p_representation )
	{
		const Desc::Handle handle
			= _representations.emplace( Builder::RepresentationState::buildCache( p_representation ) );

		_markDirty( Cache::E_RENDERER_DIRTY::REPRESENTATIONS );

		return handle;
	}

	void Renderer::patchRepresentation(
		const Desc::Handle					p_handle,
		const Cache::Representation::Data & p_representation
	)
	{
		assert( _representations.contains( p_handle ) );

		_representations.get( p_handle ).data = p_representation;
	}

	void Renderer::removeRepresentation( const Desc::Handle p_handle )
	{
		assert( _representations.contains( p_handle ) );

		_representations.erase( p_handle );

		_markDirty( Cache::E_RENDERER_DIRTY::REPRESENTATIONS );
	}

	void Renderer::setRepresentationDirty( const Desc::Handle p_handle, const Cache::E_REPRESENTATION_DIRTY p_flags )
	{
		assert( _representations.contains( p_handle ) );

		_markDirty( Cache::E_RENDERER_DIRTY::NEED_UPDATE );
		_dirtyRepresentations.emplace_back( p_handle, p_flags );
	}

	Desc::Handle Renderer::addSystem( const Cache::System & p_system )
	{
		const Desc::Handle handle = _systems.emplace( p_system );
		Builder::SystemRegistry::registerSystem( _systems, _geometries, _layouts, handle );

		_markDirty( Cache::E_RENDERER_DIRTY::ALL );
		_dirtySystems.emplace_back( handle, Cache::E_SYSTEM_DIRTY::ALL );

		return handle;
	}

	void Renderer::patchSystem( const Desc::Handle p_handle, const Cache::System::Data & p_system )
	{
		assert( _systems.contains( p_handle ) );

		_systems.get( p_handle ).data = p_system;
	}

	void Renderer::removeSystem( const Desc::Handle p_handle )
	{
		assert( _systems.contains( p_handle ) );

		_markDirty( Cache::E_RENDERER_DIRTY::NEED_UPDATE );
		_dirtySystems.emplace_back( p_handle, Cache::E_SYSTEM_DIRTY::DELETING );
	}

	Desc::Handle Renderer::addMesh( const Cache::Mesh & p_mesh )
	{
		const Desc::Handle handle = _meshes.emplace( p_mesh );
		_markDirty( Cache::E_RENDERER_DIRTY::ALL );

		return handle;
	}

	void Renderer::patchMesh( const Desc::Handle p_handle, const Core::Struct::Mesh & p_mesh )
	{
		assert( _meshes.contains( p_handle ) );

		_meshes.get( p_handle ).data = &p_mesh;
	}

	void Renderer::removeMesh( const Desc::Handle p_handle )
	{
		assert( _meshes.contains( p_handle ) );

		_meshes.erase( p_handle );
		_markDirty( Cache::E_RENDERER_DIRTY::ALL );
	}

	void Renderer::setMeshTransform( const Desc::Handle p_handle, const Mat4f & p_transform )
	{
		assert( _meshes.contains( p_handle ) );

		_meshes.get( p_handle ).transform = p_transform;
		_markDirty( Cache::E_RENDERER_DIRTY::MODELS );
	}

	bool Renderer::ensureBufferChunk( const Desc::BufferRef & p_ref )
	{
		try
		{
			const bool created = _context.ensureBufferChunk( p_ref );
			if ( not created )
			{
				return false;
			}

			Builder::RenderGraphRuntime::rebuildCommandBuffer(
				_context,
				_queue,
				_graph.getResources(),
				reinterpret_cast<uintptr_t>( &Renderer::_executeSESExternalPass ),
				reinterpret_cast<uintptr_t>( this )
			);

			return true;
		}
		catch ( ... )
		{
			_markDirty( Cache::E_RENDERER_DIRTY::COMMAND_BUFFER );
			throw;
		}
	}

	bool Renderer::releaseBufferChunk( const Desc::BufferRef & p_ref )
	{
		try
		{
			const bool released = _context.releaseBufferChunk( p_ref );
			if ( not released )
			{
				return false;
			}

			Builder::RenderGraphRuntime::rebuildCommandBuffer(
				_context,
				_queue,
				_graph.getResources(),
				reinterpret_cast<uintptr_t>( &Renderer::_executeSESExternalPass ),
				reinterpret_cast<uintptr_t>( this )
			);

			return true;
		}
		catch ( ... )
		{
			_markDirty( Cache::E_RENDERER_DIRTY::COMMAND_BUFFER );
			throw;
		}
	}

	void Renderer::setSystemTransform( const Desc::Handle p_handle, const Mat4f & p_transform )
	{
		assert( _systems.contains( p_handle ) );

		_systems.get( p_handle ).transform = p_transform;
		_markDirty( Cache::E_RENDERER_DIRTY::NEED_UPDATE );
		_dirtySystems.emplace_back( p_handle, Cache::E_SYSTEM_DIRTY::TRANSFORM );
	}

	void Renderer::setSystemPositions( const Desc::Handle p_handle, std::span<const Vec3f> p_positions )
	{
		assert( _systems.contains( p_handle ) );

		_systems.get( p_handle ).data.trajectory = p_positions;
		_markDirty( Cache::E_RENDERER_DIRTY::NEED_UPDATE );
		_dirtySystems.emplace_back( p_handle, Cache::E_SYSTEM_DIRTY::TRAJECTORY );
	}

	void Renderer::setSystemDirty( const Desc::Handle p_handle, const Cache::E_SYSTEM_DIRTY p_flags )
	{
		assert( _systems.contains( p_handle ) );

		_markDirty( Cache::E_RENDERER_DIRTY::NEED_UPDATE );
		_dirtySystems.emplace_back( p_handle, p_flags );
	}

	void Renderer::setVoxels( std::span<const Vec3f> p_mins, std::span<const Vec3f> p_maxs )
	{
		assert( p_mins.size() == p_maxs.size() );

		_voxels.mins.assign( p_mins.begin(), p_mins.end() );
		_voxels.maxs.assign( p_maxs.begin(), p_maxs.end() );
		_markDirty( Cache::E_RENDERER_DIRTY::VOXELS );
	}

	bool Renderer::_isClean() const noexcept
	{
		return _dirtyRenderer == Cache::E_RENDERER_DIRTY::NONE && _dirtySystems.empty()
			   && _dirtyRepresentations.empty();
	}

	void Renderer::_markDirty( const Cache::E_RENDERER_DIRTY p_flags ) noexcept
	{
		const bool wasClean = _isClean();
		_dirtyRenderer |= p_flags;
		if ( wasClean )
		{
			_onPending();
		}
	}

} // namespace VTX::Renderer
