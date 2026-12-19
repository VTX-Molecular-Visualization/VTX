#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace VTX::Core::Struct
{

	/**
	 * @brief Values to store.
	 */
	enum struct E_VALUE_TYPE : uint8_t
	{
		INT,
		DOUBLE,
		STRING
	};
	using PropertyValue	 = std::variant<int64_t, double, std::string>;
	using PropertyValues = std::variant<std::vector<int64_t>, std::vector<double>, std::vector<std::string>>;

	/**
	 * @brief Storage for property values (key-vector<value>).
	 */
	struct Property
	{
		std::unordered_map<std::string, PropertyValues> atoms;
		std::unordered_map<std::string, PropertyValues> residues;
		std::unordered_map<std::string, PropertyValues> molecules;
	};

	enum struct E_SYSTEM_ITEM : uint8_t;

	std::unordered_map<std::string, Core::Struct::PropertyValues> & selectProperty(
		const Core::Struct::E_SYSTEM_ITEM & p_scope,
		Core::Struct::Property &			p_value
	);

	const std::unordered_map<std::string, Core::Struct::PropertyValues> & selectProperty(
		const Core::Struct::E_SYSTEM_ITEM & p_scope,
		const Core::Struct::Property &		p_value
	);
} // namespace VTX::Core::Struct