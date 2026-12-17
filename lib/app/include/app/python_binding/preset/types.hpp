#pragma once

#include "app/ecs.hpp"
#include "app/preset/color_layout.hpp"
#include "app/preset/graphics_config.hpp"
#include "app/preset/representation.hpp"

namespace VTX::Renderer
{
	struct GraphicsConfig;
	struct Representation;

	namespace Color
	{
		struct Layout;
	}
} // namespace VTX::Renderer

namespace VTX::App::PythonBinding::Preset
{
	template<typename T>
	struct Handle
	{
		Entity entity = InvalidEntity;
	};

	using ColorLayoutHandle	   = Handle<App::Preset::ColorLayout>;
	using GraphicsConfigHandle = Handle<App::Preset::GraphicsConfig>;
	using RepresentationHandle = Handle<App::Preset::Representation>;
} // namespace VTX::App::PythonBinding::Preset
