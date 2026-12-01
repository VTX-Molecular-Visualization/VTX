#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace VTX::App::System
{

	/**
	 * @brief Values to store.
	 */
	enum struct E_VALUE_TYPE : uint8_t
	{
		INT,
		FLOAT,
		DOUBLE,
		STRING
	};
	using PropertyValue = std::variant<int, float, double, std::string>;
	using PropertyValues
		= std::variant<std::vector<int>, std::vector<float>, std::vector<double>, std::vector<std::string>>;

	/**
	 * @brief Storage for property values (key-vector<value>).
	 */
	struct Property
	{
		std::unordered_map<std::string, PropertyValues> atoms;
		std::unordered_map<std::string, PropertyValues> residues;
	};

} // namespace VTX::App::System