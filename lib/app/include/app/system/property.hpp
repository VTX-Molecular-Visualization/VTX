#pragma once

#include <string>
#include <unordered_map>
#include <variant>

namespace VTX::App::System
{
	/**
	 * @brief Custom value to store.
	 */
	using CustomValue = std::variant<int, float>;

	/**
	 * @brief Custom data structure for storing key-value pairs of various types.
	 */
	struct Property
	{ std::unordered_map<std::string, CustomValue> values; };

} // namespace VTX::App::System