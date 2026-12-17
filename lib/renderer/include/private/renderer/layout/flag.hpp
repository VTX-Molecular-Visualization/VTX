#pragma once

#include <cstdint>
#include <util/enum.hpp>

namespace VTX::Renderer::Layout
{
	using Flag = uint8_t;

	enum struct E_ELEMENT_FLAGS : uint8_t
	{
		VTX_ENUM_ENABLE_BITMASK,
		// Needed ?
		VISIBILITY = 1 << 0,
		SELECTION  = 1 << 1
	};
} // namespace VTX::Renderer::Layout
