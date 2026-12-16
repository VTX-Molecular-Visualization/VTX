#pragma once

#include <util/constants.hpp>
#include <util/math.hpp>

namespace VTX::Renderer::Config
{
	constexpr bool			ACTIVE_FOG_DEFAULT	= false;
	const Util::Color::Rgba COLOR_FOG_DEFAULT	= COLOR_GREY;
	constexpr float			FOG_NEAR_DEFAULT	= 30.f;
	constexpr float			FOG_NEAR_MIN		= 0.f;
	constexpr float			FOG_NEAR_MAX		= 1000.f;
	constexpr float			FOG_FAR_DEFAULT		= 80.f;
	constexpr float			FOG_FAR_MIN			= 0.f;
	constexpr float			FOG_FAR_MAX			= 1000.f;
	constexpr float			FOG_DENSITY_DEFAULT = 0.5f;
	constexpr float			FOG_DENSITY_MIN		= 0.f;
	constexpr float			FOG_DENSITY_MAX		= 1.f;

	struct Fog
	{
		Util::Color::Rgba color = COLOR_FOG_DEFAULT;
		float			  near = FOG_NEAR_DEFAULT;
		float			  far = FOG_FAR_DEFAULT;
		float			  density = FOG_DENSITY_DEFAULT;

		void clamp()
		{
			near	= Util::Math::clamp( near, FOG_NEAR_MIN, FOG_NEAR_MAX );
			far		= Util::Math::clamp( far, FOG_FAR_MIN, FOG_FAR_MAX );
			density = Util::Math::clamp( density, FOG_DENSITY_MIN, FOG_DENSITY_MAX );
		}
	};
} // namespace VTX::Renderer::Config
