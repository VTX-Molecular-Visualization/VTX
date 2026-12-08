#pragma once

#include "app/ecs.hpp"
#include <core/struct/property.hpp>
#include <core/struct/topology.hpp>
#include <io/json.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace VTX::App::Action::Property
{
	/**
	 * @brief Import property values from a file and a system.
	 */
	struct ImportField
	{
		VTX::IO::Json::FieldPath				   path;
		std::string								   name;
		std::optional<Core::Struct::E_SYSTEM_ITEM> scope;
	};

	struct Import
	{ void execute( Entity, const VTX::IO::Json::Document &, const std::vector<ImportField> & ); };

	/**
	 * @brief Set property values for a given system and scope.
	 */
	struct Set
	{ void execute( Entity, std::string_view, Core::Struct::E_SYSTEM_ITEM, Core::Struct::PropertyValues ); };

	/**
	 * @brief Set a single property value.
	 */
	struct SetValue
	{
		void execute(
			Entity,
			Core::Struct::E_SYSTEM_ITEM,
			Index,
			std::string_view,
			const Core::Struct::PropertyValue &
		);
	};

} // namespace VTX::App::Action::Property
