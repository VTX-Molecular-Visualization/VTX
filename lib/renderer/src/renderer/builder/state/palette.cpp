#include "renderer/builder/state/palette.hpp"

namespace VTX::Renderer::Builder::State
{
	void Palette::upload( Context::ContextWrapper & p_context, std::span<const Color::Page> p_pages )
	{
		for ( size_t i = 0; i < p_pages.size(); ++i )
		{
			p_context.setBuffer<Util::Color::Rgba>( Desc::Key { "ColorLayout" }, p_pages[ i ], i * Color::PAGE_SIZE );
		}
	}
} // namespace VTX::Renderer::Builder::State
