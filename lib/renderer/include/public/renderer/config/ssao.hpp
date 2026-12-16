#pragma once

#include <cstdint>
#include <util/math.hpp>

namespace VTX::Renderer::Config
{
	constexpr bool	ACTIVE_SSAO_DEFAULT	   = true;
	constexpr float SSAO_INTENSITY_DEFAULT = 5.f;
	constexpr float SSAO_INTENSITY_MIN	   = 1.f;
	constexpr float SSAO_INTENSITY_MAX	   = 20.f;
	constexpr float SSAO_RADIUS_DEFAULT	   = 0.5f;
	constexpr float SSAO_RADIUS_MIN		   = 0.1f;
	constexpr float SSAO_RADIUS_MAX		   = 20.f;
	constexpr float SSAO_SCALE_DEFAULT	   = 2.f;
	constexpr float SSAO_SCALE_MIN		   = 0.25f;
	constexpr float SSAO_SCALE_MAX		   = 4.f;
	constexpr float BLUR_SIZE_DEFAULT	   = 17.f;
	constexpr float BLUR_SIZE_MIN		   = 1.f;
	constexpr float BLUR_SIZE_MAX		   = 99.f;

	enum struct E_SSAO_METHOD : uint8_t
	{
		SSAO,
		SSAO_LINE,
		SAO,
		BMGTAO,
		HBAO,
		COUNT
	};

	constexpr E_SSAO_METHOD SSAO_METHOD_DEFAULT = E_SSAO_METHOD::SSAO;

	struct SSAO
	{
		E_SSAO_METHOD method = SSAO_METHOD_DEFAULT;
		float		  intensity = SSAO_INTENSITY_DEFAULT;
		float		  radius = SSAO_RADIUS_DEFAULT;
		float		  scale = SSAO_SCALE_DEFAULT;
		float		  blurSize = BLUR_SIZE_DEFAULT;

		void clamp()
		{
			intensity = Util::Math::clamp( intensity, SSAO_INTENSITY_MIN, SSAO_INTENSITY_MAX );
			radius	  = Util::Math::clamp( radius, SSAO_RADIUS_MIN, SSAO_RADIUS_MAX );
			scale	  = Util::Math::clamp( scale, SSAO_SCALE_MIN, SSAO_SCALE_MAX );
			blurSize  = Util::Math::clamp( blurSize, BLUR_SIZE_MIN, BLUR_SIZE_MAX );
		}
	};
} // namespace VTX::Renderer::Config
