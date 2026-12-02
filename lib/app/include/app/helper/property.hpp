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
	 * @brief Detects the type of property values.
	 */
	std::optional<App::System::E_VALUE_TYPE> detectType( const Util::Json::Document &, const Util::Json::FieldPath & );

	/**
	 * @brief Reads values from a JSON array and converts them to the specified type.
	 */
	App::System::PropertyValues readValues(
		const Util::Json::Document &,
		const Util::Json::FieldPath &,
		App::System::E_VALUE_TYPE
	);

	/**
	 * @brief Avoid collision of property names.
	 */
	std::vector<std::string> getNames(
		const std::vector<Util::Json::FieldPath> &,
		const std::vector<std::string> & = {}
	);

	/**
	 * @brief Gets a value from a vector of custom values.
	 */
	App::System::PropertyValue getValue( const App::System::PropertyValues &, size_t );

	/**
	 * @brief Gets a map of property names to values.
	 */
	std::map<std::string, App::System::PropertyValue> getValues( Entity, Core::Struct::E_SYSTEM_ITEM, Index );

	/**
	 * @briel Get the value of a property.
	 */
	std::optional<App::System::PropertyValue> getValue( Entity, Core::Struct::E_SYSTEM_ITEM, Index, std::string_view );

	/**
	 * @brief Checks if a property exists.
	 */
	bool hasProperty( Entity, Core::Struct::E_SYSTEM_ITEM, std::string_view );
} // namespace VTX::App::Helper::Property
