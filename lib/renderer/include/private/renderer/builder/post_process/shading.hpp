#pragma once

#include "renderer/binary_buffer.hpp"
#include "renderer/builder/post_process/ssao.hpp"
#include "renderer/config/fog.hpp"
#include "renderer/config/shading.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/graph_builder.hpp"
#include "renderer/material.hpp"
#include <cassert>
#include <optional>
#include <string_view>
#include <util/constants.hpp>
#include <util/math.hpp>
#include <utility>

namespace VTX::Renderer::Builder::PostProcess
{
	struct Shading
	{
		static constexpr std::string_view PASS				  = "Shading";
		static constexpr std::string_view OUTPUT			  = "Shaded";
		static constexpr std::string_view ENVIRONMENT_TEXTURE = "EnvMap";
		static constexpr std::string_view ENVIRONMENT_SAMPLER = "EnvMapSampler";
		static constexpr std::string_view CONFIG_BUFFER		  = "ShadingConfig";
		static constexpr std::string_view CONFIG_PARAMETER	  = "shading";

		static constexpr std::string_view MATERIAL_ALBEDO_TEXTURE	 = "MaterialAlbedoMap";
		static constexpr std::string_view MATERIAL_NORMAL_TEXTURE	 = "MaterialNormalMap";
		static constexpr std::string_view MATERIAL_METALLIC_TEXTURE	 = "MaterialMetallicMap";
		static constexpr std::string_view MATERIAL_ROUGHNESS_TEXTURE = "MaterialRoughnessMap";
		static constexpr std::string_view MATERIAL_AO_TEXTURE		 = "MaterialAmbientOcclusionMap";
		static constexpr std::string_view MATERIAL_EMISSIVE_TEXTURE	 = "MaterialEmissiveMap";
		static constexpr std::string_view MATERIAL_TEXTURE_SAMPLER	 = "MaterialMapSampler";

		static Desc::Key programName( const Config::E_SHADING p_mode )
		{
			switch ( p_mode )
			{
			case Config::E_SHADING::DIFFUSE: return "Shading.Diffuse";
			case Config::E_SHADING::GLOSSY: return "Shading.Glossy";
			case Config::E_SHADING::TOON: return "Shading.Toon";
			case Config::E_SHADING::FLAT: return "Shading.Flat";
			case Config::E_SHADING::PBR: return "Shading.PBR";
			default: assert( false ); return "Shading.Invalid";
			}
		}

		static FilePath fragmentShader( const Config::E_SHADING p_mode )
		{
			switch ( p_mode )
			{
			case Config::E_SHADING::DIFFUSE: return "shading/diffuse.slang";
			case Config::E_SHADING::GLOSSY: return "shading/glossy.slang";
			case Config::E_SHADING::TOON: return "shading/toon.slang";
			case Config::E_SHADING::FLAT: return "shading/flat.slang";
			case Config::E_SHADING::PBR: return "shading/pbr.slang";
			default: assert( false ); return {};
			}
		}

		static void addMaterialInputs( PassBuilder & p_pass )
		{
			p_pass.in( Desc::Key { ENVIRONMENT_TEXTURE }, Desc::Key { ENVIRONMENT_SAMPLER } )
				.as( "environment" )
				.in( Desc::Key { MATERIAL_ALBEDO_TEXTURE }, Desc::Key { MATERIAL_TEXTURE_SAMPLER } )
				.as( "materialAlbedo" )
				.in( Desc::Key { MATERIAL_NORMAL_TEXTURE }, Desc::Key { MATERIAL_TEXTURE_SAMPLER } )
				.as( "materialNormal" )
				.in( Desc::Key { MATERIAL_METALLIC_TEXTURE }, Desc::Key { MATERIAL_TEXTURE_SAMPLER } )
				.as( "materialMetallic" )
				.in( Desc::Key { MATERIAL_ROUGHNESS_TEXTURE }, Desc::Key { MATERIAL_TEXTURE_SAMPLER } )
				.as( "materialRoughness" )
				.in( Desc::Key { MATERIAL_AO_TEXTURE }, Desc::Key { MATERIAL_TEXTURE_SAMPLER } )
				.as( "materialAmbientOcclusion" )
				.in( Desc::Key { MATERIAL_EMISSIVE_TEXTURE }, Desc::Key { MATERIAL_TEXTURE_SAMPLER } )
				.as( "materialEmissive" );
		}

		static Desc::Key build( GraphBuilder & p_graph, const bool p_enableSSAO, const Config::E_SHADING p_mode )
		{
			const Desc::Key program = programName( p_mode );

			p_graph.buffer(
				Desc::Key { CONFIG_BUFFER },
				Desc::E_BUFFER_USAGE::UNIFORM,
				Desc::E_UPDATE_FREQUENCY::DYNAMIC,
				Desc::E_BUFFER_MUTABILITY::IMMUTABLE,
				Desc::E_BUFFER_ACCESS::NONE,
				{ makeUniform( "colorBackground", Config::COLOR_BACKGROUND_DEFAULT.toLinear() ),
				  makeUniform( "colorLight", Config::COLOR_LIGHT_DEFAULT.toLinear() ),
				  makeUniform( "colorFog", Config::COLOR_FOG_DEFAULT.toLinear() ),
				  makeUniform(
					  "specularFactor",
					  Config::SPECULAR_FACTOR_DEFAULT,
					  std::pair { Config::SPECULAR_FACTOR_MIN, Config::SPECULAR_FACTOR_MAX }
				  ),
				  makeUniform(
					  "shininess", Config::SHININESS_DEFAULT, std::pair { Config::SHININESS_MIN, Config::SHININESS_MAX }
				  ),
				  makeUniform(
					  "toonSteps",
					  Config::TOON_STEPS_DEFAULT,
					  std::pair { Config::TOON_STEPS_MIN, Config::TOON_STEPS_MAX }
				  ),
				  makeUniform(
					  "fogNear", Config::FOG_NEAR_DEFAULT, std::pair { Config::FOG_NEAR_MIN, Config::FOG_NEAR_MAX }
				  ),
				  makeUniform(
					  "fogFar", Config::FOG_FAR_DEFAULT, std::pair { Config::FOG_FAR_MIN, Config::FOG_FAR_MAX }
				  ),
				  makeUniform(
					  "fogDensity",
					  Config::FOG_DENSITY_DEFAULT,
					  std::pair { Config::FOG_DENSITY_MIN, Config::FOG_DENSITY_MAX }
				  ),
				  makeUniform( "ssaoScale", 1.f, std::pair { Config::SSAO_SCALE_MIN, Config::SSAO_SCALE_MAX } ),
				  makeUniform( "environmentEnabled", static_cast<uint32_t>( 0 ) ),
				  makeUniform( "skyboxIntensity", 1.f ),
				  makeUniform( "iblIntensity", 1.f ),
				  makeUniform(
					  "environmentRotation",
					  Config::ENVIRONMENT_ROTATION_DEFAULT,
					  std::pair { Config::ENVIRONMENT_ROTATION_MIN, Config::ENVIRONMENT_ROTATION_MAX }
				  ),
				  makeUniform(
					  "lightIntensity",
					  Config::LIGHT_INTENSITY_DEFAULT,
					  std::pair { Config::LIGHT_INTENSITY_MIN, Config::LIGHT_INTENSITY_MAX }
				  ),
				  makeUniform(
					  "ambientIntensity",
					  Config::AMBIENT_INTENSITY_DEFAULT,
					  std::pair { Config::AMBIENT_INTENSITY_MIN, Config::AMBIENT_INTENSITY_MAX }
				  ),
				  makeUniform( "materialTextureMask", static_cast<uint32_t>( 0 ) ),
				  makeUniform( "materialEmissive", Vec4f( 0.f, 0.f, 0.f, MATERIAL_EMISSIVE_INTENSITY_DEFAULT ) ),
				  makeUniform(
					  "materialMetallic",
					  MATERIAL_METALLIC_DEFAULT,
					  std::pair { MATERIAL_METALLIC_MIN, MATERIAL_METALLIC_MAX }
				  ),
				  makeUniform(
					  "materialRoughness",
					  MATERIAL_ROUGHNESS_DEFAULT,
					  std::pair { MATERIAL_ROUGHNESS_MIN, MATERIAL_ROUGHNESS_MAX }
				  ),
				  makeUniform(
					  "materialOpacity",
					  MATERIAL_OPACITY_DEFAULT,
					  std::pair { MATERIAL_OPACITY_MIN, MATERIAL_OPACITY_MAX }
				  ),
				  makeUniform(
					  "materialTextureScale",
					  MATERIAL_TEXTURE_SCALE_DEFAULT,
					  std::pair { MATERIAL_TEXTURE_SCALE_MIN, MATERIAL_TEXTURE_SCALE_MAX }
				  ),
				  makeUniform( "lightingMode", static_cast<uint32_t>( 0 ) ) },
				Desc::Key { CONFIG_PARAMETER }
			);

			PassBuilder pass = p_graph.pass( Desc::Key { PASS } );
			pass.in( "Geometry" )
				.as( "packedData" )
				.in( "Color" )
				.as( "color" )
				.in( "BlurY", p_enableSSAO ? "NearestClamp" : "NearestRepeat" )
				.as( "ambientOcclusion" )
				.in( "Depth" )
				.as( "depth" );
			addMaterialInputs( pass );
			pass.out( Desc::Key { OUTPUT } )
				.program( program )
				.shader( fragmentShader( p_mode ) )
				.endProgram()
				.endPass();

			return Desc::Key { OUTPUT };
		}

		static void upload(
			Context::ContextWrapper &			p_context,
			const Config::Shading &				p_config,
			const std::optional<Config::Fog> &	p_fog,
			const std::optional<Config::SSAO> & p_ssao
		)
		{
			BinaryBuffer140		buffer;
			const Config::Fog & fog = p_fog.value_or( Config::Fog {} );

			buffer.write( p_config.colorBackground.toLinear() );
			buffer.write( p_config.colorLight.toLinear() );
			buffer.write( fog.color.toLinear() );
			buffer.write( p_config.specularFactor );
			buffer.write( p_config.shininess );
			buffer.write( p_config.toonSteps );
			buffer.write( fog.near );
			buffer.write( fog.far );
			buffer.write( p_fog ? fog.density : 0.f );
			buffer.write( p_ssao ? p_ssao->scale : 1.f );
			buffer.write(
				static_cast<uint32_t>(
					p_config.backgroundMode == Config::E_BACKGROUND_MODE::ENVIRONMENT
					&& p_config.environmentPath.has_value()
				)
			);
			buffer.write( p_config.skyboxIntensity );
			buffer.write( p_config.iblIntensity );
			buffer.write( p_config.environmentRotation );
			buffer.write( p_config.lightIntensity );
			buffer.write( p_config.ambientIntensity );
			buffer.write( p_config.material.textureMask() );
			const Util::Color::Rgba emissiveColor(
				p_config.material.emissiveColor.x, p_config.material.emissiveColor.y, p_config.material.emissiveColor.z
			);
			const Util::Color::Rgba emissiveLinear = emissiveColor.toLinear();
			buffer.write(
				Vec4f( emissiveLinear.r(), emissiveLinear.g(), emissiveLinear.b(), p_config.material.emissiveIntensity )
			);
			buffer.write( p_config.material.metallic );
			buffer.write( p_config.material.roughness );
			buffer.write( p_config.material.opacity );
			buffer.write( p_config.material.textureScale );

			static_assert(
				static_cast<uint32_t>( Config::E_SHADING::DIFFUSE ) == 0
					&& static_cast<uint32_t>( Config::E_SHADING::GLOSSY ) == 1
					&& static_cast<uint32_t>( Config::E_SHADING::TOON ) == 2
					&& static_cast<uint32_t>( Config::E_SHADING::FLAT ) == 3
					&& static_cast<uint32_t>( Config::E_SHADING::PBR ) == 4
					&& static_cast<uint32_t>( Config::E_SHADING::COUNT ) == 5,
				"E_SHADING must match the LIGHTING_MODE_* constants of shading/lighting.slang."
			);
			buffer.write( static_cast<uint32_t>( p_config.mode ) );
			buffer.close();

			p_context.setBuffer( Desc::Key { CONFIG_BUFFER }, buffer.bytes() );
		}

		static void loadEnvironment( Context::ContextWrapper &, const Config::Shading & );
		static void loadMaterialTextures( Context::ContextWrapper &, const Config::Shading & );
	};
} // namespace VTX::Renderer::Builder::PostProcess
