#pragma once

#include <cstdint>

namespace VTX::Renderer::Context
{
	/**
	 * @brief All options.
	 */
	enum struct E_OPTION : uint8_t
	{
		VSYNC,
		GPU_TIMING
	};
} // namespace VTX::Renderer::Context
