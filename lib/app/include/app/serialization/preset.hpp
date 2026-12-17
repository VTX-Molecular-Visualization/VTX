#pragma once

#include "app/preset/color_layout.hpp"
#include <io/json.hpp>

namespace VTX::App::Preset
{
	/**
	 * @brief Serialize to_json and from_json functions for color layout.
	 */
	void to_json( IO::Json::Document & p_json, const ColorLayout & p_layout );
	void from_json( const IO::Json::Document & p_json, ColorLayout & p_layout );
} // namespace VTX::App::Preset
