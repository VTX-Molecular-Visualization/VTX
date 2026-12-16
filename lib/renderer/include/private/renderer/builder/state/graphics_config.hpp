#pragma once

#include "renderer/context/context_wrapper.hpp"
#include "renderer/graphics_config.hpp"

namespace VTX::Renderer::Builder::State
{
	struct GraphicsConfig
	{
		static void upload( Context::ContextWrapper & p_context, const VTX::Renderer::GraphicsConfig & p_config );
	};
} // namespace VTX::Renderer::Builder::State
