#pragma once

#include <io/json.hpp>
#include <renderer/graphics_config.hpp>
#include <renderer/material.hpp>
#include <renderer/representation.hpp>

/**
 * @brief Generate to_json and from_json functions for renderer types.
 */
namespace VTX::Renderer
{
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
		Representation,
		hasSphere,
		radiusSphereFixed,
		radiusSphereAdd,
		isRadiusSphereFixed,
		sphereOpacity,
		hasCylinder,
		radiusCylinder,
		cylinderColorBlending,
		cylinderOpacity,
		hasRibbon,
		ribbonColorBlending,
		ribbonOpacity,
		hasSes,
		sesComputeMode,
		sesProbeRadius,
		sesOpacity
	)

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT( MaterialTexture, path, uvIndex )

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
		Material,
		emissiveColor,
		emissiveIntensity,
		metallic,
		roughness,
		opacity,
		textureScale,
		albedoTexture,
		normalTexture,
		metallicTexture,
		roughnessTexture,
		ambientOcclusionTexture,
		emissiveTexture,
		doubleSided
	)
} // namespace VTX::Renderer

namespace VTX::Renderer::Config
{
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
		Shading,
		mode,
		colorLight,
		colorBackground,
		specularFactor,
		shininess,
		toonSteps,
		lightIntensity,
		ambientIntensity,
		backgroundMode,
		environmentPath,
		environmentFaceSize,
		skyboxIntensity,
		iblIntensity,
		environmentRotation
	)

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT( SSAO, method, intensity, radius, scale, blurSize )

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT( Outline, color, sensitivity, thickness )

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT( Fog, color, near, far, density )

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT( ChromaticAberration, red, green, blue )

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT( Pixelize, size, background )

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
		CRT,
		curvatureX,
		curvatureY,
		ratio,
		graninessX,
		graninessY,
		vignetteRoundness,
		vignetteIntensity,
		brightness
	)

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT( Selection, color )

	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT( ToneMapping, mode, exposure )
} // namespace VTX::Renderer::Config

namespace VTX::Renderer
{
	NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
		GraphicsConfig,
		shading,
		ssao,
		outline,
		fog,
		chromaticAberration,
		pixelize,
		crt,
		selection,
		toneMapping
	)
} // namespace VTX::Renderer
