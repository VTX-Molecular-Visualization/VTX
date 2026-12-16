#pragma once

#include "renderer/context/opengl_context.hpp"
#include <cstdint>
#include <variant>

namespace VTX::Renderer::Context
{
	/**
	 * @brief Available backends.
	 */
	enum struct E_BACKEND : uint8_t
	{
		OPENGL
	};

	/**
	 * @brief Context infos for no-gui mode.
	 */
	struct HeadlessContextInfo
	{ E_BACKEND backend = E_BACKEND::OPENGL; };

	/**
	 * @brief Context infos created by gui.
	 */
	struct ExternalContextInfo
	{ std::variant<OpenGLSurface> surface; };
} // namespace VTX::Renderer::Context
