#pragma once

#include "renderer/builder/render_graph_build.hpp"
#include "renderer/caches.hpp"
#include "renderer/camera.hpp"
#include "renderer/color.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/geometry/geometries.hpp"
#include "renderer/graphics_config.hpp"
#include "renderer/layout/layouts.hpp"
#include "renderer/material.hpp"
#include "renderer/render_graph.hpp"
#include "renderer/representation.hpp"
#include "renderer/struct_infos.hpp"
#include <functional>
#include <optional>
#include <unordered_set>
#include <util/atomic_callback.hpp>
#include <util/math/bitset.hpp>
#include <util/resolution.hpp>
#include <vector>

namespace VTX::Renderer
{
	/**
	 * @brief The renderer, only accessed from the facade.
	 */
	class Renderer
	{
	  public:
		/**
		 * @brief Constructor.
		 */
		Renderer( size_t p_width = 0, size_t p_height = 0 );
		Renderer( const Renderer & )			 = delete;
		Renderer & operator=( const Renderer & ) = delete;
		Renderer( Renderer && )					 = delete;
		Renderer & operator=( Renderer && )		 = delete;
		~Renderer()								 = default;

		/**
		 * @brief Accessors.
		 */
		size_t width() const noexcept { return _width; }

		size_t height() const noexcept { return _height; }

		RenderGraph & graph() noexcept { return _graph; }

		/**
		 * @brief Set graphic context.
		 */
		void setDefault();
		void setOpenGL( const Context::HeadlessContextInfo &, const FilePath & p_applicationDir );
		void setOpenGL( const Context::ExternalContextInfo &, const FilePath & p_applicationDir );

		/**
		 * @brief Resize the renderer.
		 */
		void resize( size_t, size_t );

		/**
		 * @brief Set default framebuffer id.
		 */
		void setDefaultFramebuffer( uint32_t );

		/**
		 * @brief Clean all.
		 */
		void clear();

		/**
		 * @brief The main render loop.
		 * @return true if rendered, false if nothing updated.
		 */
		bool render( float = 0, float = 0 ) noexcept;

		/**
		 * @brief Push data to the renderer.
		 */
		void setCamera( const Camera &, const Vec3f &, const Mat4f &, const Mat4f & );
		void setGraphicsConfig( const GraphicsConfig & );
		void setColorLayout( const Color::Layout & );
		void setGradientLayouts( const Color::GradientLayoutArray & );
		void setVoxels( std::span<const Vec3f>, std::span<const Vec3f> );

		/**
		 * @brief Add/remove systems.
		 */
		Desc::Handle addSystem( const Cache::System & );
		void		 patchSystem( Desc::Handle, const Cache::System::Data & );
		void		 removeSystem( Desc::Handle );

		/**
		 * @brief Add/remove triangle meshes.
		 */
		Desc::Handle addMesh( const Cache::Mesh & );
		void		 patchMesh( Desc::Handle, const Core::Struct::Mesh & );
		void		 removeMesh( Desc::Handle );
		void		 setMeshTransform( Desc::Handle, const Mat4f & );

		/**
		 * @brief Add/remove representation presets.
		 */
		Desc::Handle addRepresentation( const Representation & );
		void		 patchRepresentation( Desc::Handle, const Cache::Representation::Data & );
		void		 removeRepresentation( Desc::Handle );

		void setRepresentationDirty( Desc::Handle, Cache::E_REPRESENTATION_DIRTY );

		/**
		 * @brief Ensure a physical chunk exists for a chunked render graph buffer.
		 * @return true
		 * if a command buffer rebuild was required.
		 */
		bool ensureBufferChunk( const Desc::BufferRef & );
		bool releaseBufferChunk( const Desc::BufferRef & );

		/**
		 * @brief Push system data.
		 */
		void setSystemTransform( Desc::Handle, const Mat4f & );

		/**
		 * @brief Push frame.
		 */
		void setSystemPositions( Desc::Handle, std::span<const Vec3f> );

		/**
		 * @brief Update system data.
		 */
		void setSystemDirty( Desc::Handle, Cache::E_SYSTEM_DIRTY );

		/**
		 * @brief Exports the renderer to an array of pixels.
		 */
		std::vector<std::byte> snapshot(
			const std::optional<Util::Resolution> & p_resolution		= std::nullopt,
			std::optional<float>					p_backgroundOpacity = std::nullopt
		);

		/**
		 * @brief Get the id of the the data stored in the given pixel.
		 * @return ( AtomId, 0 ) for
		 * an atom, ( AtomId1, AtomId2 ) for a bond.
		 */
		Vec2i getPickedIds( size_t, size_t ) const;

		/**
		 * @brief Ask for a render update.
		 */
		void setNeedUpdate() noexcept { _markDirty( Cache::E_RENDERER_DIRTY::NEED_UPDATE ); }

		/**
		 * @brief Force update each frame.
		 */
		void setForceUpdate( const bool p_value ) noexcept
		{
			_forceUpdate = p_value;
			if ( _forceUpdate )
			{
				_markDirty( Cache::E_RENDERER_DIRTY::NEED_UPDATE );
			}
		}

		/**
		 * @brief Force update each frame.
		 */
		void setVSync( const bool p_value ) { _context.setOption( Desc::E_OPTION::VSYNC, p_value ); }

		/**
		 * @brief Get the current renderer infos.
		 */
		const StructInfos & getInfos( bool = false );

		/**
		 * @brief Set pending callback.
		 */
		void setOnPending( const Util::AtomicCallback::Function p_function, void * const p_context ) noexcept
		{ _onPending.set( p_function, p_context ); }

		/**
		 * @brief Callback when ready.
		 */
		std::function<void( const StructInfos & )> onReady;

		/**
		 * @brief Resolve shaders dir.
		 */
		static FilePath getShadersDir( const FilePath & p_applicationDir );

	  private:
		/**
		 * @brief Render _graph to handle the rendering pipeline.
		 */
		RenderGraph _graph;

		/**
		 * @brief Current pipeline configuration.
		 */
		std::optional<Builder::PipelineConfig> _config;
		Cache::GraphicsConfig				   _graphicsConfig;
		Cache::ColorLayout					   _colorLayout;

		/**
		 * @brief Render queue built from the _graph.
		 */
		Desc::RenderQueue _queue;

		/**
		 * @brief Vertex layouts.
		 */
		Layouts _layouts;

		/**
		 * @brief Geometries.
		 */
		Geometries _geometries;

		/**
		 * @brief Wrapper to handle the graphic APIs.
		 */
		Context::ContextWrapper _context;

		/**
		 * @brief Size.
		 */
		size_t _width;
		size_t _height;

		/**
		 * @brief Force update each frame.
		 */
		bool _forceUpdate = false;

		/**
		 * @brief Dirty entries.
		 */
		template<typename T>
			requires std::is_enum_v<T>
		struct DirtyEntry
		{
			Desc::Handle handle;
			T			 flags;
		};

		using DirtySystem		  = DirtyEntry<Cache::E_SYSTEM_DIRTY>;
		using DirtyRepresentation = DirtyEntry<Cache::E_REPRESENTATION_DIRTY>;

		/**
		 * @brief Pending renderer refreshes flushed at frame start.
		 */
		Cache::E_RENDERER_DIRTY			 _dirtyRenderer = Cache::E_RENDERER_DIRTY::NONE;
		std::vector<DirtySystem>		 _dirtySystems;
		std::vector<DirtyRepresentation> _dirtyRepresentations;
		bool							 _flushRetried = false;

		/**
		 * @brief Renderer infos.
		 */
		StructInfos _infos;

		/**
		 * @brief Cached data to update.
		 */
		Cache::Camera						_camera;
		Cache::Voxels						_voxels;
		ResourcePool<Cache::System>			_systems;
		ResourcePool<Cache::Mesh>			_meshes;
		ResourcePool<Cache::Representation> _representations;

		/**
		 * @brief Pending callback.
		 */
		Util::AtomicCallback _onPending;

		/**
		 * @brief Manage pending renderer refreshes.
		 */
		class Flush;

		void _rebuildCommandBuffer();
		void _flushDirty();
		void _clearDirty() noexcept;

		/**
		 * @brief Check if pending refreshes.
		 */
		bool _isClean() const noexcept;

		/**
		 * @brief Mark something as dirty.
		 */
		void _markDirty( Cache::E_RENDERER_DIRTY ) noexcept;

		/**
		 * @brief Rebuild command buffer and fire event.
		 */
		void _onOpenGLSet();

		/**
		 * @brief The main render loop that call each generated instruction.
		 */
		void _render( const float, const float ) const noexcept { _context.execute(); }

		/**
		 * @brief Execute external pass.
		 * TODO: better abstraction.
		 */
		static void _executeSESExternalPass( uintptr_t );
	};
} // namespace VTX::Renderer
