#pragma once

#include "renderer/caches.hpp"
#include "renderer/camera.hpp"
#include "renderer/color.hpp"
#include "renderer/context/context_info.hpp"
#include "renderer/graphics_config.hpp"
#include "renderer/representation.hpp"
#include "renderer/struct_infos.hpp"
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <util/atomic_callback.hpp>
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
		~Renderer();

		/**
		 * @brief Accessors.
		 */
		size_t width() const noexcept;
		size_t height() const noexcept;

		/**
		 * @brief Set graphic context.
		 */
		void setBackend( const Context::HeadlessContextInfo &, const FilePath & p_applicationDir );
		void setBackend( const Context::ExternalContextInfo &, const FilePath & p_applicationDir );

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
		void setNeedUpdate() noexcept;

		/**
		 * @brief Force update each frame.
		 */
		void setForceUpdate( bool ) noexcept;

		/**
		 * @brief Force update each frame.
		 */
		void setVSync( bool );

		/**
		 * @brief Active GPU timing for performance profiling.
		 */
		void setGPUTiming( bool );

		/**
		 * @brief Get the current renderer infos.
		 */
		const StructInfos & getInfos( bool = false );

		/**
		 * @brief Set pending callback.
		 */
		void setOnPending( Util::AtomicCallback::Function, void * ) noexcept;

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
		 * @brief pImpl.
		 */
		struct Impl;
		std::unique_ptr<Impl> _impl;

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
		void _onBackendSet();

		/**
		 * @brief Set the renderer to a null backend (no rendering).
		 */
		void _setNullBackend();

		/**
		 * @brief The main render loop that call each generated instruction.
		 */
		void _render( float, float ) const noexcept;
	};
} // namespace VTX::Renderer
