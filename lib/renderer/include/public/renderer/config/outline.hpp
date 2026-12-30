#pragma once

#include <util/constants.hpp>
#include <util/math.hpp>
#include <util/types.hpp>

namespace VTX::Renderer::Config
{
	constexpr bool			ACTIVE_OUTLINE_DEFAULT		= false;
	const Util::Color::Rgba COLOR_OUTLINE_DEFAULT		= COLOR_WHITE;
	constexpr float			OUTLINE_SENSITIVITY_DEFAULT = 0.5f;
	constexpr float			OUTLINE_SENSITIVITY_MIN		= 0.f;
	constexpr float			OUTLINE_SENSITIVITY_MAX		= 1.f;
	constexpr uint32_t		OUTLINE_THICKNESS_DEFAULT	= 1;
	constexpr uint32_t		OUTLINE_THICKNESS_MIN		= 1;
	constexpr uint32_t		OUTLINE_THICKNESS_MAX		= 5;

	struct Outline
	{
		Util::Color::Rgba color		  = COLOR_OUTLINE_DEFAULT;
		float			  sensitivity = OUTLINE_SENSITIVITY_DEFAULT;
		uint32_t		  thickness	  = OUTLINE_THICKNESS_DEFAULT;

		void clamp()
		{
			sensitivity = Util::Math::clamp( sensitivity, OUTLINE_SENSITIVITY_MIN, OUTLINE_SENSITIVITY_MAX );
			thickness	= Util::Math::clamp( thickness, OUTLINE_THICKNESS_MIN, OUTLINE_THICKNESS_MAX );
		}
	};
} // namespace VTX::Renderer::Config
