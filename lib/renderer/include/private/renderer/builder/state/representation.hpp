#pragma once

#include "renderer/builder/state/representation_attribute.hpp"
#include "renderer/context/context_wrapper.hpp"
#include <span>

namespace VTX::Renderer::Builder::State
{
	struct Representation
	{
		static void upload(
			Context::ContextWrapper &					   p_context,
			std::span<const RepresentationAttribute::Data> p_representations
		);
	};
} // namespace VTX::Renderer::Builder::State
