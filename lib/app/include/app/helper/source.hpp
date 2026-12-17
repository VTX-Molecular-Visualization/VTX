#pragma once

#include "app/ecs.hpp"
#include <renderer/source/key.hpp>

namespace VTX::App::Helper::Source
{
	/**
	 * @brief Converts an Entity to a Renderer::Source::Key.
	 */
	inline Renderer::Source::Key toKey( const Entity p_entity )
	{ return static_cast<Renderer::Source::Key>( entt::to_integral( p_entity ) ); }

	/**
	 * @brief Converts a Renderer::Source::Key to an Entity.
	 */
	inline Entity toEntity( const Renderer::Source::Key p_key )
	{ return static_cast<Entity>( static_cast<entt::id_type>( p_key ) ); }
} // namespace VTX::App::Helper::Source
