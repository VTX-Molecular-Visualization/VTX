#pragma once

#include "app/ecs.hpp"
#include <compare>
#include <core/struct/property.hpp>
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
	 * @brief Represents a property name and its associated scope.
	 */
	struct PropertyName
	{
		std::string					name;
		Core::Struct::E_SYSTEM_ITEM scope;

		auto operator<=>( const PropertyName & ) const = default;
	};

	/**
	 * @brief Detects the type of property values.
	 */
	std::optional<Core::Struct::E_VALUE_TYPE> detectType( const Util::Json::Document &, const Util::Json::FieldPath & );

	/**
	 * @brief Reads values from a JSON array and converts them to the specified type.
	 */
	Core::Struct::PropertyValues readValues(
		const Util::Json::Document &,
		const Util::Json::FieldPath &,
		Core::Struct::E_VALUE_TYPE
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
	Core::Struct::PropertyValue getValue( const Core::Struct::PropertyValues &, size_t );

	/**
	 * @brief Gets a map of property names to values.
	 */
	std::map<std::string, Core::Struct::PropertyValue> getValues( Entity, Core::Struct::E_SYSTEM_ITEM, Index );

	/**
	 * @briel Get the value of a property.
	 */
	std::optional<Core::Struct::PropertyValue> getValue( Entity, Core::Struct::E_SYSTEM_ITEM, Index, std::string_view );

	/**
	 * @brief Checks if a property exists.
	 */
	bool hasProperty( Entity, Core::Struct::E_SYSTEM_ITEM, std::string_view );

	/**
	 * @brief Checks if a property is numeric.
	 */
	bool isNumericProperty( Entity, Core::Struct::E_SYSTEM_ITEM, std::string_view );

	/**
	 * @briel List all numeric property names.
	 */
	std::vector<std::string> getNumericNames( Entity, Core::Struct::E_SYSTEM_ITEM );

	/**
	 * @briel List all numeric property names.
	 */
	std::vector<PropertyName> getNumericProperties( Entity );

	/**
	 * @briel List all selected numeric property names.
	 */
	std::vector<PropertyName> getSelectedNumericProperties();
} // namespace VTX::App::Helper::Property
