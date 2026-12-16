#pragma once

#include "renderer/builder/state/camera_attribute.hpp"
#include "renderer/context/context_wrapper.hpp"

namespace VTX::Renderer::Builder::State
{
	struct Camera
	{
		static void upload( Context::ContextWrapper & p_context, const CameraAttribute::Data & p_data );
	};
} // namespace VTX::Renderer::Builder::State
