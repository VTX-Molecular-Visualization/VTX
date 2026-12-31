#pragma once

#include <util/math.hpp>
#include <util/types.hpp>

namespace VTX::Renderer::Config
{
	constexpr bool	   ACTIVE_PIXELIZE_DEFAULT	   = false;
	constexpr uint32_t PIXELIZE_SIZE_DEFAULT	   = 5;
	constexpr uint32_t PIXELIZE_SIZE_MIN		   = 1;
	constexpr uint32_t PIXELIZE_SIZE_MAX		   = 15;
	constexpr bool	   PIXELIZE_BACKGROUND_DEFAULT = true;

	struct Pixelize
	{
		uint32_t size		= PIXELIZE_SIZE_DEFAULT;
		bool	 background = PIXELIZE_BACKGROUND_DEFAULT;

		void clamp() { size = Util::Math::clamp( size, PIXELIZE_SIZE_MIN, PIXELIZE_SIZE_MAX ); }
	};
} // namespace VTX::Renderer::Config
