#pragma once

#include <util/math.hpp>

namespace VTX::Renderer::Config
{
	constexpr bool	ACTIVE_CHROMAB_DEFAULT = false;
	constexpr float CHROMAB_RED_DEFAULT	   = 0.f;
	constexpr float CHROMAB_GREEN_DEFAULT  = -0.01f;
	constexpr float CHROMAB_BLUE_DEFAULT   = -0.02f;
	constexpr float CHROMAB_RGB_MIN		   = -0.05f;
	constexpr float CHROMAB_RGB_MAX		   = 0.f;

	struct ChromaticAberration
	{
		float red = CHROMAB_RED_DEFAULT;
		float green = CHROMAB_GREEN_DEFAULT;
		float blue = CHROMAB_BLUE_DEFAULT;

		void clamp()
		{
			red	  = Util::Math::clamp( red, CHROMAB_RGB_MIN, CHROMAB_RGB_MAX );
			green = Util::Math::clamp( green, CHROMAB_RGB_MIN, CHROMAB_RGB_MAX );
			blue  = Util::Math::clamp( blue, CHROMAB_RGB_MIN, CHROMAB_RGB_MAX );
		}
	};
} // namespace VTX::Renderer::Config
