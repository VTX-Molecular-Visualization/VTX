#pragma once

#include "app/ecs.hpp"
#include <optional>
#include <string>
#include <util/uid.hpp>

namespace VTX::IO
{
	struct Metadata;
} // namespace VTX::IO

namespace VTX::App::Helper::Scene
{
	std::string getSystemName( const IO::Metadata & );

	/**
	 * @brief Retrieve a system with the corresponding name. Initially meant to be used for scripting purposes.
	 */
	Entity getSystemByName( std::string_view );

	/**
	 * @brief Retrieve a system with the corresponding pdb.
	 */
	Entity getSystemByPdb( std::string_view );

	/**
	 * @brief Retrieve a system with the corresponding file name.
	 */
	Entity getSystemByFileName( std::string_view );

	/**
	 * @brief Get all system entities.
	 */
	std::vector<Entity> getAllSystems();

	/**
	 * @brief Find system by element UID.
	 */
	std::optional<Entity> findSystemByAtomUID( UID32 );
	std::optional<Entity> findSystemByResidueUID( UID32 );

} // namespace VTX::App::Helper::Scene
