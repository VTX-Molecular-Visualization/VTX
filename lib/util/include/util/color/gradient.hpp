#pragma once

#include "util/color/rgba.hpp"
#include "util/types.hpp"
#include <span>
#include <string_view>

namespace VTX::Util::Color
{
	/**
	 * Gradients (hardcoded).
	 */
	enum struct E_GRADIENT : uint8_t
	{
		BATLOW,
		BATLOW_W,
		BATLOW_K,
		GLASGOW,
		LIPARI,
		NAVIA,
		HAWAII,
		BUDA,
		IMOLA,
		OSLO,
		GRAY_C,
		NUUK,
		DEVON,
		LAJOLLA,
		BAMAKO,
		DAVOS,
		BILBAO,
		LAPAZ,
		ACTON,
		TURKU,
		TOKYO,
		BROC,
		CORK,
		VIK,
		LISBON,
		TOFINO,
		BERLIN,
		BAM,
		ROMA,
		DELPHI,
		VANIMO,
		MANAGUA,
		STON,
		COUNT
	};

	constexpr size_t	 GRADIENT_SIZE			  = 256;
	constexpr size_t	 GRADIENT_COUNT			  = static_cast<size_t>( E_GRADIENT::COUNT );
	constexpr E_GRADIENT FIRST_DIVERGING_GRADIENT = E_GRADIENT::BROC;

	std::span<const Rgba> getGradientColors( const E_GRADIENT p_gradient );
	std::string_view	  getGradientName( const E_GRADIENT p_gradient );
} // namespace VTX::Util::Color
