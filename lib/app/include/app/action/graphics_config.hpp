#pragma once

#include "app/ecs.hpp"
#include "app/helper/preset.hpp"
#include "app/preset/graphics_config.hpp"
#include "app/services.hpp"
#include "app/session.hpp"
#include <filesystem>
#include <optional>
#include <renderer/baker.hpp>
#include <util/string.hpp>
#include <util/types.hpp>

namespace VTX::App::Action::GraphicsConfig
{
	namespace Detail
	{
		template<typename T>
		T & ensure( std::optional<T> & p_config, const T & p_default )
		{
			if ( not p_config )
			{
				p_config = p_default;
			}

			return *p_config;
		}

		inline std::optional<FilePath> prepareEnvironmentPath( const FilePath & p_path, const uint p_faceSize )
		{
			if ( p_path.empty() || not std::filesystem::exists( p_path ) )
			{
				return std::nullopt;
			}

			if ( Util::String::toLower( p_path.extension().string() ) == ".ktx2" )
			{
				return p_path;
			}
			if ( not Renderer::Baker::isEnvironmentMapFile( p_path ) )
			{
				return std::nullopt;
			}

			// FilePath ktxPath = SESSION().getHdrisDir() / FilePath( p_path.filename() ).replace_extension( ".ktx2" );
			// if ( ( not std::filesystem::exists( ktxPath )
			//	   || std::filesystem::last_write_time( p_path ) > std::filesystem::last_write_time( ktxPath ) )
			//	 && not Renderer::Baker::bakeEnvironmentMapToKtx( p_path, ktxPath, p_faceSize ) )
			// {
			//	return std::nullopt;
			// }

			// return ktxPath;

			return p_path;
		}
	} // namespace Detail

	/**
	 * @brief Change a render settings value.
	 */
	template<VTX::Renderer::E_GRAPHICS_CONFIG_VALUES S, typename T>
	struct Change
	{
		void execute( const Entity p_e, const T & p_value )
		{
			Helper::Preset::checkEditable( p_e );
			REG().patch<App::Preset::GraphicsConfig>(
				p_e,
				[ p_value ]( App::Preset::GraphicsConfig & p_config )
				{
					if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::SHADING_MODE )
					{
						p_config.shading.mode = static_cast<Renderer::Config::E_SHADING>( p_value );
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::COLOR_LIGHT )
					{
						p_config.shading.colorLight = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::LIGHT_INTENSITY )
					{
						p_config.shading.lightIntensity = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::AMBIENT_INTENSITY )
					{
						p_config.shading.ambientIntensity = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::BACKGROUND_MODE )
					{
						p_config.shading.backgroundMode = static_cast<Renderer::Config::E_BACKGROUND_MODE>( p_value );
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::COLOR_BACKGROUND )
					{
						p_config.shading.colorBackground = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::SPECULAR_FACTOR )
					{
						p_config.shading.specularFactor = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::SHININESS )
					{
						p_config.shading.shininess = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::TOON_STEPS )
					{
						p_config.shading.toonSteps = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::ENVIRONMENT_PATH )
					{
						p_config.shading.environmentPath
							= Detail::prepareEnvironmentPath( p_value, p_config.shading.environmentFaceSize );
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::SKYBOX_INTENSITY )
					{
						p_config.shading.skyboxIntensity = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::IBL_INTENSITY )
					{
						p_config.shading.iblIntensity = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::ENVIRONMENT_ROTATION )
					{
						p_config.shading.environmentRotation = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::TONE_MAPPING_MODE )
					{
						p_config.toneMapping.mode = static_cast<Renderer::Config::E_TONE_MAPPING>( p_value );
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::TONE_MAPPING_EXPOSURE )
					{
						p_config.toneMapping.exposure = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::ACTIVE_SSAO )
					{
						p_config.ssao
							= p_value ? std::optional<Renderer::Config::SSAO> { Renderer::Config::SSAO {} }
									  : std::nullopt;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::SSAO_INTENSITY )
					{
						Detail::ensure( p_config.ssao, Renderer::Config::SSAO {} ).intensity = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::SSAO_METHOD )
					{
						Detail::ensure( p_config.ssao, Renderer::Config::SSAO {} ).method
							= static_cast<Renderer::Config::E_SSAO_METHOD>( p_value );
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::SSAO_SCALE )
					{
						Detail::ensure( p_config.ssao, Renderer::Config::SSAO {} ).scale = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::BLUR_SIZE )
					{
						Detail::ensure( p_config.ssao, Renderer::Config::SSAO {} ).blurSize = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::ACTIVE_FOG )
					{
						p_config.fog
							= p_value ? std::optional<Renderer::Config::Fog> { Renderer::Config::Fog {} }
									  : std::nullopt;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::COLOR_FOG )
					{
						Detail::ensure( p_config.fog, Renderer::Config::Fog {} ).color = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::FOG_NEAR )
					{
						Detail::ensure( p_config.fog, Renderer::Config::Fog {} ).near = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::FOG_FAR )
					{
						Detail::ensure( p_config.fog, Renderer::Config::Fog {} ).far = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::FOG_DENSITY )
					{
						Detail::ensure( p_config.fog, Renderer::Config::Fog {} ).density = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::ACTIVE_OUTLINE )
					{
						p_config.outline
							= p_value ? std::optional<
											Renderer::Config::Outline> { Renderer::Config::Outline {} }
									  : std::nullopt;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::COLOR_OUTLINE )
					{
						Detail::ensure( p_config.outline, Renderer::Config::Outline {} ).color = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::OUTLINE_SENSITIVITY )
					{
						Detail::ensure( p_config.outline, Renderer::Config::Outline {} ).sensitivity
							= p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::OUTLINE_THICKNESS )
					{
						Detail::ensure( p_config.outline, Renderer::Config::Outline {} ).thickness
							= p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::ACTIVE_CHROMAB )
					{
						p_config.chromaticAberration
							= p_value ? std::make_optional<Renderer::Config::ChromaticAberration>() : std::nullopt;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::CHROMAB_RED )
					{
						Detail::ensure( p_config.chromaticAberration,
										Renderer::Config::ChromaticAberration {} )
							.red = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::CHROMAB_GREEN )
					{
						Detail::ensure( p_config.chromaticAberration,
										Renderer::Config::ChromaticAberration {} )
							.green = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::CHROMAB_BLUE )
					{
						Detail::ensure( p_config.chromaticAberration,
										Renderer::Config::ChromaticAberration {} )
							.blue = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::ACTIVE_PIXELIZE )
					{
						p_config.pixelize
							= p_value ? std::optional<
											Renderer::Config::Pixelize> { Renderer::Config::Pixelize {} }
									  : std::nullopt;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::PIXELIZE_SIZE )
					{
						Detail::ensure( p_config.pixelize, Renderer::Config::Pixelize {} ).size = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::PIXELIZE_BACKGROUND )
					{
						Detail::ensure( p_config.pixelize, Renderer::Config::Pixelize {} ).background
							= p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::ACTIVE_CRT )
					{
						p_config.crt
							= p_value ? std::optional<Renderer::Config::CRT> { Renderer::Config::CRT {} }
									  : std::nullopt;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::CRT_CURVATURE_X )
					{
						Detail::ensure( p_config.crt, Renderer::Config::CRT {} ).curvatureX = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::CRT_CURVATURE_Y )
					{
						Detail::ensure( p_config.crt, Renderer::Config::CRT {} ).curvatureY = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::CRT_RATIO )
					{
						Detail::ensure( p_config.crt, Renderer::Config::CRT {} ).ratio = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::CRT_GRANINESS_X )
					{
						Detail::ensure( p_config.crt, Renderer::Config::CRT {} ).graninessX = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::CRT_GRANINESS_Y )
					{
						Detail::ensure( p_config.crt, Renderer::Config::CRT {} ).graninessY = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::CRT_VIGNETTE_ROUNDNESS )
					{
						Detail::ensure( p_config.crt, Renderer::Config::CRT {} ).vignetteRoundness
							= p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::CRT_VIGNETTE_INTENSITY )
					{
						Detail::ensure( p_config.crt, Renderer::Config::CRT {} ).vignetteIntensity
							= p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::CRT_BRIGHTNESS )
					{
						Detail::ensure( p_config.crt, Renderer::Config::CRT {} ).brightness = p_value;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::ACTIVE_SELECTION )
					{
						p_config.selection
							= p_value ? std::optional<
											Renderer::Config::Selection> { Renderer::Config::Selection {} }
									  : std::nullopt;
					}
					else if constexpr ( S == Renderer::E_GRAPHICS_CONFIG_VALUES::COLOR_SELECTION )
					{
						Detail::ensure( p_config.selection, Renderer::Config::Selection {} ).color
							= p_value;
					}
					else
					{
					}

					p_config.clamp();
				} );
		}
	};

} // namespace VTX::App::Action::GraphicsConfig
