#include "renderer/builder/state/color_layout.hpp"

namespace VTX::Renderer::Builder::State
{
	void ColorLayout::upload( Context::ContextWrapper & p_context, std::span<const Color::LayoutArray> p_pages )
	{
		for ( size_t i = 0; i < p_pages.size(); ++i )
		{
			p_context.setBuffer<Util::Color::Rgba>(
				Desc::Key { "ColorLayout" }, p_pages[ i ], i * Color::COLOR_LAYOUT_SIZE
			);
		}
	}
} // namespace VTX::Renderer::Builder::State
