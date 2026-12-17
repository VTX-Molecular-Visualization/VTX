#pragma once

#include <array>
#include <util/color/rgba.hpp>
#include <util/constants.hpp>
#include <util/types.hpp>

namespace VTX::Renderer
{
	/**
	 * @brief Color index in the layout.
	 */
	using ColorIndex = uint8_t;

	/**
	 * @brief Palette index in the layout.
	 */
	using PaletteIndex = uint16_t;
} // namespace VTX::Renderer

namespace VTX::Renderer::Color
{
	constexpr size_t PAGE_SIZE	  = TypeCount<ColorIndex>;
	constexpr size_t PAGE_COUNT	  = TypeCount<PaletteIndex> / PAGE_SIZE;
	constexpr size_t PALETTE_SIZE = PAGE_COUNT * PAGE_SIZE;

	using Page = std::array<Util::Color::Rgba, PAGE_SIZE>;
} // namespace VTX::Renderer::Color
