#pragma once

#include "renderer/builder/state/model_attribute.hpp"
#include "renderer/context/context_wrapper.hpp"
#include <span>

namespace VTX::Renderer::Builder::State
{
	struct Model
	{
		static void upload( Context::ContextWrapper & p_context, std::span<const ModelAttribute::Data> p_models );
	};
} // namespace VTX::Renderer::Builder::State
