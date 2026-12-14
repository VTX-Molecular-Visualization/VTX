#include "renderer/renderer.hpp"
#include "renderer/builder/render_graph_build.hpp"
#include "renderer/builder/state/representation_attribute.hpp"
#include "renderer/builder/system/registry.hpp"
#include <util/chrono.hpp>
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
			_rebuildCommandBuffer();
		}
		catch ( const std::exception & p_e )
		{
			VTX_ERROR( "{}", p_e.what() );
			VTX_ERROR( "Can not build default backend" );
		}
	}

	FilePath Renderer::getShadersDir( const FilePath & p_applicationDir ) { return p_applicationDir / "shaders"; }

	void Renderer::setOpenGL( const Context::HeadlessContextInfo & p_contextInfo, const FilePath & p_applicationDir )
	{
		const Util::ScopedChrono timer( "[RENDERER] setOpenGL46 / headless context" );

		_context.setOpenGL( _width, _height, p_contextInfo, getShadersDir( p_applicationDir ) );
		_onOpenGLSet();
	}

	void Renderer::setOpenGL( const Context::ExternalContextInfo & p_contextInfo, const FilePath & p_applicationDir )
	{
		const Util::ScopedChrono timer( "[RENDERER] setOpenGL46 / external context" );

		_context.setOpenGL( _width, _height, p_contextInfo, getShadersDir( p_applicationDir ) );
		_onOpenGLSet();
	}

	void Renderer::_onOpenGLSet()
	{
		try
		{
			_rebuildCommandBuffer();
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
		_voxels = {};
		_clearDirty();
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

			setDefault();
			_clearDirty();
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

	void Renderer::_rebuildCommandBuffer()
	{
		Builder::RenderGraphRuntime::rebuildCommandBuffer(
			_context,
			_queue,
			_graph.getResources(),
			reinterpret_cast<uintptr_t>( &Renderer::_executeSESExternalPass ),
			reinterpret_cast<uintptr_t>( this )
		);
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
			= _representations.emplace( Builder::State::RepresentationAttribute::buildCache( p_representation ) );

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
		Builder::System::Registry::registerSystem( _systems, _geometries, _layouts, handle );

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

			_rebuildCommandBuffer();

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

			_rebuildCommandBuffer();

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
