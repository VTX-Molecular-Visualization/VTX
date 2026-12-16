#pragma once

#include "renderer/config/chromatic_aberration.hpp"
#include "renderer/config/crt.hpp"
#include "renderer/config/fog.hpp"
#include "renderer/config/outline.hpp"
#include "renderer/config/pixelize.hpp"
#include "renderer/config/selection.hpp"
#include "renderer/config/shading.hpp"
#include "renderer/config/ssao.hpp"
#include "renderer/config/tone_mapping.hpp"
#include <optional>

namespace VTX::Renderer
{
	enum struct E_GRAPHICS_CONFIG_VALUES : uint8_t
	{
		ACTIVE_SSAO,
		SSAO_METHOD,
		SSAO_SCALE,
		SSAO_INTENSITY,
		BLUR_SIZE,

		SHADING_MODE,
		COLOR_LIGHT,
		LIGHT_INTENSITY,
		AMBIENT_INTENSITY,
		BACKGROUND_MODE,
		COLOR_BACKGROUND,
		SPECULAR_FACTOR,
		SHININESS,
		TOON_STEPS,
		ENVIRONMENT_PATH,
		SKYBOX_INTENSITY,
		IBL_INTENSITY,
		ENVIRONMENT_ROTATION,
		TONE_MAPPING_MODE,
		TONE_MAPPING_EXPOSURE,

		ACTIVE_FOG,
		COLOR_FOG,
		FOG_NEAR,
		FOG_FAR,
		FOG_DENSITY,

		ACTIVE_OUTLINE,
		COLOR_OUTLINE,
		OUTLINE_SENSITIVITY,
		OUTLINE_THICKNESS,

		ACTIVE_CHROMAB,
		CHROMAB_RED,
		CHROMAB_GREEN,
		CHROMAB_BLUE,

		ACTIVE_PIXELIZE,
		PIXELIZE_SIZE,
		PIXELIZE_BACKGROUND,

		ACTIVE_CRT,
		CRT_CURVATURE_X,
		CRT_CURVATURE_Y,
		CRT_RATIO,
		CRT_GRANINESS_X,
		CRT_GRANINESS_Y,
		CRT_VIGNETTE_ROUNDNESS,
		CRT_VIGNETTE_INTENSITY,
		CRT_BRIGHTNESS,

		ACTIVE_SELECTION,
		COLOR_SELECTION
	};

	struct GraphicsConfig
	{
		Config::Shading shading;
		std::optional<Config::SSAO> ssao
			= Config::ACTIVE_SSAO_DEFAULT ? std::optional<Config::SSAO> { Config::SSAO {} } : std::nullopt;
		std::optional<Config::Outline> outline
			= Config::ACTIVE_OUTLINE_DEFAULT ? std::optional<Config::Outline> { Config::Outline {} } : std::nullopt;
		std::optional<Config::Fog> fog
			= Config::ACTIVE_FOG_DEFAULT ? std::optional<Config::Fog> { Config::Fog {} } : std::nullopt;
		std::optional<Config::ChromaticAberration> chromaticAberration
			= Config::ACTIVE_CHROMAB_DEFAULT
				? std::optional<Config::ChromaticAberration> { Config::ChromaticAberration {} }
				: std::nullopt;
		std::optional<Config::Pixelize> pixelize
			= Config::ACTIVE_PIXELIZE_DEFAULT ? std::optional<Config::Pixelize> { Config::Pixelize {} } : std::nullopt;
		std::optional<Config::CRT> crt
			= Config::ACTIVE_CRT_DEFAULT ? std::optional<Config::CRT> { Config::CRT {} } : std::nullopt;
		std::optional<Config::Selection> selection
			= Config::ACTIVE_SELECTION_DEFAULT
				? std::optional<Config::Selection> { Config::Selection {} }
				: std::nullopt;
		Config::ToneMapping toneMapping;

		void clamp()
		{
			shading.clamp();
			if ( ssao )
			{
				ssao->clamp();
			}
			if ( outline )
			{
				outline->clamp();
			}
			if ( fog )
			{
				fog->clamp();
			}
			if ( chromaticAberration )
			{
				chromaticAberration->clamp();
			}
			if ( pixelize )
			{
				pixelize->clamp();
			}
			if ( crt )
			{
				crt->clamp();
			}
			toneMapping.clamp();
		}
	};
} // namespace VTX::Renderer
