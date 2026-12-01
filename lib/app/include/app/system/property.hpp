#pragma once

#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

namespace VTX::App::System
{
	/**
	 * @brief Custom value to store.
	 */
	using CustomValues
		= std::variant<std::vector<int>, std::vector<float>, std::vector<double>, std::vector<std::string>>;

	/**
	 * @brief Custom data structure for storing key-value pairs of various types.
	 */
	struct Property
	{
		std::unordered_map<std::string, CustomValues> atoms;
		std::unordered_map<std::string, CustomValues> residues;
	};

} // namespace VTX::App::System