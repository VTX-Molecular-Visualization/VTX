#pragma once

#include "app/ecs.hpp"
#include "app/system/property.hpp"
#include <core/struct/topology.hpp>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <util/json.hpp>
#include <vector>

namespace VTX::App::Helper::Property
{
	/**
	 * @brief Result of type detection.
	 */
	struct Detection
	{
		std::vector<App::System::E_VALUE_TYPE> types;
		bool								   mixed = false;
	};

	/**
	 * @brief Detects the types of values in a JSON array.
	 */
	Detection detectTypes( const Util::Json::Document &, const Util::Json::FieldPath & );

	/**
	 * @brief Reads values from a JSON array and converts them to the specified type.
	 */
	App::System::PropertyValues readValues(
		const Util::Json::Document &,
		const Util::Json::FieldPath &,
		App::System::E_VALUE_TYPE
	);

	/**
	 * @brief Gets a value from a vector of custom values.
	 */
	App::System::PropertyValue getValue( const App::System::PropertyValues &, size_t );

	/**
	 * @brief Gets a map of property names to values for a given system and scope.
	 */
	std::map<std::string, App::System::PropertyValue> getValues( Entity, Core::Struct::E_SYSTEM_ITEM, Index );

	std::optional<App::System::PropertyValue> getValue( Entity, Core::Struct::E_SYSTEM_ITEM, Index, std::string_view );
} // namespace VTX::App::Helper::Property
