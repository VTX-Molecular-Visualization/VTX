#pragma once

#include "renderer/material.hpp"
#include <cstdint>
#include <optional>
#include <util/constants.hpp>
#include <util/filesystem.hpp>
#include <util/math.hpp>
#include <util/types.hpp>

namespace VTX::Renderer::Config
{
	enum struct E_SHADING : uint8_t
	{
		DIFFUSE,
		GLOSSY,
		TOON,
		FLAT,
		PBR,
		COUNT
	};

	enum struct E_BACKGROUND_MODE : uint8_t
	{
		COLOR,
		ENVIRONMENT,
		COUNT
	};

	constexpr E_SHADING			SHADING_MODE_DEFAULT		 = E_SHADING::DIFFUSE;
	constexpr E_BACKGROUND_MODE BACKGROUND_MODE_DEFAULT		 = E_BACKGROUND_MODE::COLOR;
	const Util::Color::Rgba		COLOR_LIGHT_DEFAULT			 = COLOR_WHITE;
	const Util::Color::Rgba		COLOR_BACKGROUND_DEFAULT	 = COLOR_BLACK;
	constexpr float				SPECULAR_FACTOR_DEFAULT		 = 0.4f;
	constexpr float				SPECULAR_FACTOR_MIN			 = 0.f;
	constexpr float				SPECULAR_FACTOR_MAX			 = 1.f;
	constexpr float				SHININESS_DEFAULT			 = 32.f;
	constexpr float				SHININESS_MIN				 = 0.f;
	constexpr float				SHININESS_MAX				 = 128.f;
	constexpr uint32_t			TOON_STEPS_DEFAULT			 = 4;
	constexpr uint32_t			TOON_STEPS_MIN				 = 1;
	constexpr uint32_t			TOON_STEPS_MAX				 = 15;
	constexpr float				LIGHT_INTENSITY_DEFAULT		 = 2.f;
	constexpr float				LIGHT_INTENSITY_MIN			 = 0.f;
	constexpr float				LIGHT_INTENSITY_MAX			 = 10.f;
	constexpr float				AMBIENT_INTENSITY_DEFAULT	 = 0.01f;
	constexpr float				AMBIENT_INTENSITY_MIN		 = 0.f;
	constexpr float				AMBIENT_INTENSITY_MAX		 = 10.f;
	constexpr float				ENVIRONMENT_ROTATION_DEFAULT = 0.f;
	constexpr float				ENVIRONMENT_ROTATION_MIN	 = 0.f;
	constexpr float				ENVIRONMENT_ROTATION_MAX	 = TWO_PIf;
	constexpr float				SKYBOX_INTENSITY_DEFAULT	 = 1.f;
	constexpr float				SKYBOX_INTENSITY_MIN		 = 1.f / 1024.f;
	constexpr float				SKYBOX_INTENSITY_MAX		 = 1024.f;
	constexpr float				SKYBOX_INTENSITY_EV_MIN		 = -10.f;
	constexpr float				SKYBOX_INTENSITY_EV_MAX		 = 10.f;
	constexpr float				IBL_INTENSITY_DEFAULT		 = 1.f;
	constexpr float				IBL_INTENSITY_MIN			 = 1.f / 1024.f;
	constexpr float				IBL_INTENSITY_MAX			 = 1024.f;
	constexpr float				IBL_INTENSITY_EV_MIN		 = -10.f;
	constexpr float				IBL_INTENSITY_EV_MAX		 = 10.f;

	struct Shading
	{
		E_SHADING				mode			 = SHADING_MODE_DEFAULT;
		Util::Color::Rgba		colorLight		 = COLOR_LIGHT_DEFAULT;
		Util::Color::Rgba		colorBackground	 = COLOR_BACKGROUND_DEFAULT;
		float					specularFactor	 = SPECULAR_FACTOR_DEFAULT;
		float					shininess		 = SHININESS_DEFAULT;
		uint32_t				toonSteps		 = TOON_STEPS_DEFAULT;
		float					lightIntensity	 = LIGHT_INTENSITY_DEFAULT;
		float					ambientIntensity = AMBIENT_INTENSITY_DEFAULT;
		E_BACKGROUND_MODE		backgroundMode	 = BACKGROUND_MODE_DEFAULT;
		std::optional<FilePath> environmentPath;
		uint32_t				environmentFaceSize = 1024;
		float					skyboxIntensity		= SKYBOX_INTENSITY_DEFAULT;
		float					iblIntensity		= IBL_INTENSITY_DEFAULT;
		float					environmentRotation = ENVIRONMENT_ROTATION_DEFAULT;
		Material				material;

		void clamp()
		{
			specularFactor	 = Util::Math::clamp( specularFactor, SPECULAR_FACTOR_MIN, SPECULAR_FACTOR_MAX );
			shininess		 = Util::Math::clamp( shininess, SHININESS_MIN, SHININESS_MAX );
			toonSteps		 = Util::Math::clamp( toonSteps, TOON_STEPS_MIN, TOON_STEPS_MAX );
			lightIntensity	 = Util::Math::clamp( lightIntensity, LIGHT_INTENSITY_MIN, LIGHT_INTENSITY_MAX );
			ambientIntensity = Util::Math::clamp( ambientIntensity, AMBIENT_INTENSITY_MIN, AMBIENT_INTENSITY_MAX );
			skyboxIntensity	 = Util::Math::clamp( skyboxIntensity, SKYBOX_INTENSITY_MIN, SKYBOX_INTENSITY_MAX );
			iblIntensity	 = Util::Math::clamp( iblIntensity, IBL_INTENSITY_MIN, IBL_INTENSITY_MAX );
			environmentRotation
				= Util::Math::clamp( environmentRotation, ENVIRONMENT_ROTATION_MIN, ENVIRONMENT_ROTATION_MAX );
		}
	};
} // namespace VTX::Renderer::Config
