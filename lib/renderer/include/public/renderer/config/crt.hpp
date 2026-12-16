#pragma once

#include <util/math.hpp>

namespace VTX::Renderer::Config
{
	constexpr bool	ACTIVE_CRT_DEFAULT			   = false;
	constexpr float CRT_CURVATURE_X_DEFAULT		   = 1.8f;
	constexpr float CRT_CURVATURE_Y_DEFAULT		   = 2.1f;
	constexpr float CRT_CURVATURE_MIN			   = 1.f;
	constexpr float CRT_CURVATURE_MAX			   = 10.f;
	constexpr float CRT_RATIO_DEFAULT			   = 0.75f;
	constexpr float CRT_RATIO_MIN				   = 0.1f;
	constexpr float CRT_RATIO_MAX				   = 1.f;
	constexpr float CRT_GRANINESS_X_DEFAULT		   = 1.35f;
	constexpr float CRT_GRANINESS_Y_DEFAULT		   = 0.35f;
	constexpr float CRT_GRANINESS_MIN			   = 0.f;
	constexpr float CRT_GRANINESS_MAX			   = 5.f;
	constexpr float CRT_VIGNETTE_ROUNDNESS_DEFAULT = 180.f;
	constexpr float CRT_VIGNETTE_ROUNDNESS_MIN	   = 1.f;
	constexpr float CRT_VIGNETTE_ROUNDNESS_MAX	   = 1000.f;
	constexpr float CRT_VIGNETTE_INTENSITY_DEFAULT = 0.85f;
	constexpr float CRT_VIGNETTE_INTENSITY_MIN	   = 0.f;
	constexpr float CRT_VIGNETTE_INTENSITY_MAX	   = 5.f;
	constexpr float CRT_BRIGHTNESS_DEFAULT		   = 2.f;
	constexpr float CRT_BRIGHTNESS_MIN			   = 1.f;
	constexpr float CRT_BRIGHTNESS_MAX			   = 10.f;

	struct CRT
	{
		float curvatureX = CRT_CURVATURE_X_DEFAULT;
		float curvatureY = CRT_CURVATURE_Y_DEFAULT;
		float ratio = CRT_RATIO_DEFAULT;
		float graninessX = CRT_GRANINESS_X_DEFAULT;
		float graninessY = CRT_GRANINESS_Y_DEFAULT;
		float vignetteRoundness = CRT_VIGNETTE_ROUNDNESS_DEFAULT;
		float vignetteIntensity = CRT_VIGNETTE_INTENSITY_DEFAULT;
		float brightness = CRT_BRIGHTNESS_DEFAULT;

		void clamp()
		{
			curvatureX		  = Util::Math::clamp( curvatureX, CRT_CURVATURE_MIN, CRT_CURVATURE_MAX );
			curvatureY		  = Util::Math::clamp( curvatureY, CRT_CURVATURE_MIN, CRT_CURVATURE_MAX );
			ratio			  = Util::Math::clamp( ratio, CRT_RATIO_MIN, CRT_RATIO_MAX );
			graninessX		  = Util::Math::clamp( graninessX, CRT_GRANINESS_MIN, CRT_GRANINESS_MAX );
			graninessY		  = Util::Math::clamp( graninessY, CRT_GRANINESS_MIN, CRT_GRANINESS_MAX );
			vignetteRoundness = Util::Math::clamp( vignetteRoundness, CRT_VIGNETTE_ROUNDNESS_MIN, CRT_VIGNETTE_ROUNDNESS_MAX );
			vignetteIntensity = Util::Math::clamp( vignetteIntensity, CRT_VIGNETTE_INTENSITY_MIN, CRT_VIGNETTE_INTENSITY_MAX );
			brightness		  = Util::Math::clamp( brightness, CRT_BRIGHTNESS_MIN, CRT_BRIGHTNESS_MAX );
		}
	};
} // namespace VTX::Renderer::Config
