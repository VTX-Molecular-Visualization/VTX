#pragma once

#include "renderer/descriptors.hpp"

namespace VTX::Renderer::Layout
{
	/**
	 * @brief Attribute buffer of a layout, read by shaders.
	 */
	struct Attribute
	{
		Desc::Key	 name;
		Desc::E_TYPE type;
		Desc::Key	 parameter;
	};
} // namespace VTX::Renderer::Layout
