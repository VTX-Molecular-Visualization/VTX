#pragma once

#include "app/ecs.hpp"
#include "app/system/property.hpp"
#include <core/struct/topology.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <util/json.hpp>
#include <vector>

namespace VTX::App::Action::Property
{
	/**
	 * @brief Import property values from a file and a system.
	 */
	struct ImportField
	{
		Util::Json::FieldPath					   path;
		std::string								   name;
		std::optional<Core::Struct::E_SYSTEM_ITEM> scope;
	};

	struct Import
	{ void execute( Entity, const Util::Json::Document &, const std::vector<ImportField> & ); };

	/**
	 * @brief Set property values for a given system and scope.
	 */
	struct Set
	{ void execute( Entity, std::string_view, Core::Struct::E_SYSTEM_ITEM, App::System::PropertyValues ); };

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
			const App::System::PropertyValue &
		);
	};

} // namespace VTX::App::Action::Property
