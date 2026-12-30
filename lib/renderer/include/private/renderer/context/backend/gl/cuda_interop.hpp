#pragma once

#include "renderer/context/interop.hpp"
#include "renderer/descriptors.hpp"
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace VTX::Renderer::Context::Backend::GL
{
	/**
	 * @brief OpenGL-CUDA interop helper.
	 */
	class CudaInterop
	{
	  public:
		/**
		 * @brief Constructors.
		 */
		CudaInterop();
		~CudaInterop();

		/**
		 * @brief Availability.
		 */
		void				refreshAvailability( uint32_t p_probeBuffer );
		InteropAvailability availability() const;

		/**
		 * @brief Clear all registered buffers.
		 */
		void clear();

		/**
		 * @brief Map/unmap an OpenGL graphics buffer to a CUDA device pointer.
		 */
		struct BufferRequest
		{
			Desc::Key			 key;
			uint32_t			 graphicsBufferId = 0;
			Desc::E_BUFFER_USAGE usage			  = Desc::E_BUFFER_USAGE::NONE;
		};

		std::vector<InteropBufferMapping> mapBuffers( std::span<const BufferRequest> );
		void							  unmapBuffer( const Desc::Key & );

		/**
		 * @brief Unregister a buffer when a buffer is invalidated (resized for example).
		 */
		void unregisterBuffer( const Desc::Key & );

	  private:
		/**
		 * @brief Pimpl for CUDA isolation.
		 */
		struct Impl;
		std::unique_ptr<Impl> _impl;
	};
} // namespace VTX::Renderer::Context::Backend::GL
