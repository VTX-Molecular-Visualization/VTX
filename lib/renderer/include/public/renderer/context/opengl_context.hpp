#pragma once

#include <cstdint>
#include <functional>

namespace VTX::Renderer::Context
{
	/**
	 * @brief Version.
	 */
	constexpr uint32_t OPENGL_MAJOR_VERSION = 4;
	constexpr uint32_t OPENGL_MINOR_VERSION = 6;

	/**
	 * @brief OpenGL surface descriptor.
	 */
	struct OpenGLSurface
	{
		std::function<void *( const char * )> getProcAddress;
		std::function<void()>				  swapBuffers;
		std::function<void( int )>			  setSwapInterval;
		uint32_t							  defaultFramebuffer = 0;
	};
} // namespace VTX::Renderer::Context
