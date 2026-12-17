#include "app/pass/scene_updater.hpp"
#include "app/helper/aabb.hpp"
#include "app/preset/color_layout.hpp"
#include "app/preset/graphics_config.hpp"
#include "app/preset/material.hpp"
#include "app/scene/color_layout.hpp"
#include "app/scene/graphics_config.hpp"
#include "app/scene/material.hpp"
#include "app/services.hpp"
#include "app/setting/accessibility.hpp"
#include <algorithm>
#include <array>
#include <core/struct/mesh.hpp>
#include <core/struct/topology.hpp>
#include <renderer/color.hpp>
#include <renderer/renderer.hpp>
#include <util/color/gradient.hpp>
#include <util/math/aabb.hpp>
#include <util/math/transform.hpp>

namespace VTX::App::Pass
{
	namespace
	{
		static_assert( Util::Color::GRADIENT_SIZE == Renderer::Color::PAGE_SIZE );
		static_assert( 1 + Util::Color::GRADIENT_COUNT <= Renderer::Color::PAGE_COUNT );

		std::array<Renderer::Color::Page, Util::Color::GRADIENT_COUNT> _gradientPages()
		{
			std::array<Renderer::Color::Page, Util::Color::GRADIENT_COUNT> pages;
			for ( size_t i = 0; i < Util::Color::GRADIENT_COUNT; ++i )
			{
				const std::span<const Util::Color::Rgba> colors
					= Util::Color::getGradientColors( static_cast<Util::Color::E_GRADIENT>( i ) );
				std::ranges::copy( colors, pages[ i ].begin() );
			}
			return pages;
		}

		Preset::ColorLayoutArray _toHighContrast( Preset::ColorLayoutArray p_colors )
		{
			for ( Util::Color::Rgba & color : p_colors )
			{
				color = color.toHighContrast();
			}
			return p_colors;
		}

		Preset::ColorLayoutArray _toColorblind( Preset::ColorLayoutArray p_colors )
		{
			for ( Util::Color::Rgba & color : p_colors )
			{
				color = color.toColorblind();
			}
			return p_colors;
		}
	} // namespace

	SceneUpdater::SceneUpdater( const Entity & p_ent ) : _entity( p_ent )
	{
		auto & reg = REG();

		const std::array<Renderer::Color::Page, Util::Color::GRADIENT_COUNT> gradientPages = _gradientPages();
		RENDERER().setPalette( gradientPages, 1 );

		// Update functions.
		_transformUpdatedConnection
			= reg.on_update<Util::Math::Transform>().connect<&SceneUpdater::_onUpdateTransform>( this );
		_systemDestroyedConnection
			= reg.on_destroy<Core::Struct::Topology>().connect<&SceneUpdater::_onSceneItemDestroy>( this );
		_meshDestroyedConnection
			= reg.on_destroy<Core::Struct::Mesh>().connect<&SceneUpdater::_onSceneItemDestroy>( this );
		// TODO: Keep only construct and use custom event to update each value at once.
		_graphicsConfigConstructedConnection
			= reg.on_construct<Scene::GraphicsConfig>().connect<&SceneUpdater::_onUpdateGraphicsConfig>( this );
		_graphicsConfigUpdatedConnection
			= reg.on_update<Scene::GraphicsConfig>().connect<&SceneUpdater::_onUpdateGraphicsConfig>( this );
		_colorLayoutConstructedConnection
			= reg.on_construct<Scene::ColorLayout>().connect<&SceneUpdater::_onUpdateColorLayout>( this );
		_colorLayoutUpdatedConnection
			= reg.on_update<Scene::ColorLayout>().connect<&SceneUpdater::_onUpdateColorLayout>( this );

		_graphicsConfigPresetUpdatedConnection
			= reg.on_update<Preset::GraphicsConfig>().connect<&SceneUpdater::_onUpdateGraphicsConfigPreset>( this );
		_colorLayoutPresetUpdatedConnection
			= reg.on_update<Preset::ColorLayout>().connect<&SceneUpdater::_onUpdateColorLayoutPreset>( this );
		_materialConstructedConnection
			= reg.on_construct<Scene::Material>().connect<&SceneUpdater::_onUpdateMaterial>( this );
		_materialUpdatedConnection = reg.on_update<Scene::Material>().connect<&SceneUpdater::_onUpdateMaterial>( this );
		_materialPresetUpdatedConnection
			= reg.on_update<Preset::Material>().connect<&SceneUpdater::_onUpdateMaterialPreset>( this );
		_accessibilityUpdatedConnection
			= reg.on_update<Setting::Accessibility>().connect<&SceneUpdater::_onUpdateAccessibility>( this );
	}

	void SceneUpdater::_onUpdateTransform( Registry & p_r, Entity p_e )
	{
		// TODO: maybe be used custom event instead of this.
		const bool isSceneItem
			= p_r.all_of<Util::Math::AABB>( p_e )
			  && ( p_r.all_of<Core::Struct::Topology>( p_e ) || p_r.all_of<Core::Struct::Mesh>( p_e ) );

		if ( isSceneItem )
		{
			Helper::AABB::invalidateScene();
		}
	}

	void SceneUpdater::_onSceneItemDestroy( Registry &, Entity ) { Helper::AABB::invalidateScene(); }

	void SceneUpdater::_onUpdateGraphicsConfig( Registry & p_r, Entity )
	{
		auto &					 renderer = RENDERER();
		const auto &			 instance = p_r.get<Scene::GraphicsConfig>( _entity );
		Preset::GraphicsConfig	 config	  = p_r.get<Preset::GraphicsConfig>( instance.preset );

		if ( const Scene::Material * const material = p_r.try_get<Scene::Material>( _entity ) )
		{
			if ( p_r.valid( material->preset ) && p_r.all_of<Preset::Material>( material->preset ) )
			{
				config.shading.material = p_r.get<Preset::Material>( material->preset );
			}
		}

		renderer.setGraphicsConfig( config );
	}

	void SceneUpdater::_onUpdateMaterial( Registry & p_r, Entity )
	{
		if ( p_r.all_of<Scene::GraphicsConfig>( _entity ) )
		{
			_onUpdateGraphicsConfig( p_r, _entity );
		}
	}

	void SceneUpdater::_onUpdateColorLayout( Registry & p_r, Entity )
	{
		auto &					 renderer = RENDERER();
		const auto &			 instance = p_r.get<Scene::ColorLayout>( _entity );
		Preset::ColorLayoutArray colors	  = p_r.get<Preset::ColorLayout>( instance.preset ).colors;

		const auto & accessibility = ECS::getFirstComponent<Setting::Accessibility>();
		switch ( accessibility.colorMode )
		{
		case Setting::E_COLOR_ACCESSIBILITY_MODE::DEFAULT: break;
		case Setting::E_COLOR_ACCESSIBILITY_MODE::HIGH_CONTRAST: colors = _toHighContrast( colors ); break;
		case Setting::E_COLOR_ACCESSIBILITY_MODE::COLORBLIND: colors = _toColorblind( colors ); break;
		}

		renderer.setPalette( std::span<const Renderer::Color::Page>( &colors, 1 ) );
	}

	void SceneUpdater::_onUpdateGraphicsConfigPreset( Registry & p_r, Entity p_e )
	{
		auto & instance = p_r.get<Scene::GraphicsConfig>( _entity );
		if ( instance.preset == p_e )
		{
			_onUpdateGraphicsConfig( p_r, _entity );
		}
	}

	void SceneUpdater::_onUpdateColorLayoutPreset( Registry & p_r, Entity p_e )
	{
		auto & instance = p_r.get<Scene::ColorLayout>( _entity );
		if ( instance.preset == p_e )
		{
			_onUpdateColorLayout( p_r, _entity );
		}
	}

	void SceneUpdater::_onUpdateMaterialPreset( Registry & p_r, Entity p_e )
	{
		const Scene::Material * const instance = p_r.try_get<Scene::Material>( _entity );
		if ( instance != nullptr && instance->preset == p_e )
		{
			_onUpdateMaterial( p_r, _entity );
		}
	}

	void SceneUpdater::_onUpdateAccessibility( Registry & p_r, Entity )
	{
		if ( p_r.all_of<Scene::ColorLayout>( _entity ) )
		{
			_onUpdateColorLayout( p_r, _entity );
		}
	}

} // namespace VTX::App::Pass
