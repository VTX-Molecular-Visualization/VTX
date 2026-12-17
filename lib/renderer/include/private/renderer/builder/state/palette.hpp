#pragma once

#include "renderer/color.hpp"
#include "renderer/context/context_wrapper.hpp"
#include <span>

namespace VTX::Renderer::Builder::State
{
	struct Palette
	{
		static void upload( Context::ContextWrapper & p_context, std::span<const Color::Page> p_pages );
	};
} // namespace VTX::Renderer::Builder::State
