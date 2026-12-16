#pragma once

#include "renderer/color.hpp"
#include "renderer/context/context_wrapper.hpp"
#include <span>

namespace VTX::Renderer::Builder::State
{
	struct ColorLayout
	{
		static void upload( Context::ContextWrapper & p_context, std::span<const Color::LayoutArray> p_pages );
	};
} // namespace VTX::Renderer::Builder::State
