#pragma once

#include "app/ecs.hpp"
#include "app/generic/name.hpp"
#include "app/generic/readonly.hpp"
#include "app/preset/color_layout.hpp"
#include "app/preset/graphics_config.hpp"
#include "app/preset/material.hpp"
#include "app/preset/representation.hpp"
#include <algorithm>
#include <optional>
#include <string_view>
#include <util/exceptions.hpp>
#include <util/string.hpp>
#include <util/types.hpp>

namespace VTX::App::Helper::Preset
{
	/**
	 * @brief Check if a preset with the given name exists in the library.
	 */
	template<typename T>
	bool exists( const std::string_view p_name, const Entity p_excluded = InvalidEntity )
	{
		const std::string name = Util::String::toLower( std::string( p_name ) );
		auto			  view = REG().view<App::Generic::Name, T>();
		return std::ranges::any_of(
			view,
			[ &view, &name, p_excluded ]( const Entity entity )
			{
				const auto & presetName = view.template get<App::Generic::Name>( entity ).name;
				return entity != p_excluded && Util::String::toLower( presetName ) == name;
			}
		);

	} // namespace VTX::App::Helper::Scene

	/**
	 * @brief Generate a preset name not used in the library.
	 */
	template<typename T>
	std::string generateUniqueName( const std::string_view p_name, const Entity p_excluded = InvalidEntity )
	{
		return Util::String::generateUniqueName(
			p_name, [ p_excluded ]( const std::string_view p_candidate ) { return exists<T>( p_candidate, p_excluded ); }
		);
	}

	/**
	 * @brief Get a preset entity by its name.
	 * Get user preset, built-in instead.
	 */
	template<typename T>
	std::optional<Entity> getByName( const std::string_view p_name )
	{
		const std::string	  name = Util::String::toLower( std::string( p_name ) );
		auto				  view = REG().view<App::Generic::Name, T>();
		std::optional<Entity> readOnly;
		for ( const Entity entity : view )
		{
			const auto & presetName = view.template get<App::Generic::Name>( entity ).name;
			if ( Util::String::toLower( presetName ) != name )
			{
				continue;
			}

			if ( not REG().all_of<Generic::ReadOnly>( entity ) )
			{
				return entity;
			}

			if ( not readOnly )
			{
				readOnly = entity;
			}
		}
		return readOnly;
	}

	/**
	 * @brief Throw if the preset can't be modified.
	 */
	inline void checkEditable( const Entity p_preset )
	{
		if ( REG().all_of<Generic::ReadOnly>( p_preset ) )
		{
			throw VTXException( "Cannot modify a read-only preset." );
		}
	}

	/**
	 * @brief Default preset values.
	 * // TODO: move to settings.
	 */
	template<typename T>
	inline constexpr uint VERSION = 1;

	template<typename T>
	inline constexpr std::string_view TYPE_NAME = "";

	template<>
	inline constexpr std::string_view TYPE_NAME<App::Preset::Representation> = "representation";

	template<>
	inline constexpr std::string_view TYPE_NAME<App::Preset::ColorLayout> = "color_layout";

	template<>
	inline constexpr std::string_view TYPE_NAME<App::Preset::GraphicsConfig> = "graphics_config";

	template<>
	inline constexpr std::string_view TYPE_NAME<App::Preset::Material> = "material";

	template<typename T>
	inline constexpr std::string_view DEFAULT_NAME = "Default";

	template<>
	inline constexpr std::string_view DEFAULT_NAME<App::Preset::Representation> = "Sticks and Ribbons";

	template<>
	inline constexpr std::string_view DEFAULT_NAME<App::Preset::ColorLayout> = "JMol";

	template<typename T>
	std::optional<Entity> getDefault()
	{
		if ( const std::optional<Entity> entity = getByName<T>( DEFAULT_NAME<T> ) )
		{
			return entity;
		}

		auto view = REG().view<App::Generic::Name, T>();
		if ( view.begin() == view.end() )
		{
			return std::nullopt;
		}
		return *view.begin();
	}

} // namespace VTX::App::Helper::Preset
