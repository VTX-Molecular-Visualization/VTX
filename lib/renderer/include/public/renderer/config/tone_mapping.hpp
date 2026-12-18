#pragma once

#include <cstdint>
#include <util/math.hpp>

namespace VTX::Renderer::Config
{
	enum struct E_TONE_MAPPING : uint8_t
	{
		NONE,
		LDR,
		REINHARD,
		ACES,
		UNCHARTED,

		COUNT
	};

	constexpr E_TONE_MAPPING TONE_MAPPING_MODE_DEFAULT	   = E_TONE_MAPPING::REINHARD;
	constexpr float			 TONE_MAPPING_EXPOSURE_DEFAULT = 1.f;
	constexpr float			 TONE_MAPPING_EXPOSURE_MIN	   = 1.f / 1024.f;
	constexpr float			 TONE_MAPPING_EXPOSURE_MAX	   = 1024.f;
	constexpr float			 TONE_MAPPING_EXPOSURE_EV_MIN  = -10.f;
	constexpr float			 TONE_MAPPING_EXPOSURE_EV_MAX  = 10.f;

	struct ToneMapping
	{
		E_TONE_MAPPING mode = TONE_MAPPING_MODE_DEFAULT;
		float		   exposure = TONE_MAPPING_EXPOSURE_DEFAULT;

		void clamp() { exposure = Util::Math::clamp( exposure, TONE_MAPPING_EXPOSURE_MIN, TONE_MAPPING_EXPOSURE_MAX ); }
	};
} // namespace VTX::Renderer::Config
