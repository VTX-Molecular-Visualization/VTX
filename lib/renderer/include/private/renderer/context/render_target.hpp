#pragma once

#include <cstdint>

namespace VTX::Renderer::Context
{
	/**
	 * @brief Set render target for the graphics pipeline.
	 */
	enum struct E_RENDER_TARGET : uint8_t
	{
		SCREEN,
		OFFSCREEN
	};
} // namespace VTX::Renderer::Context
