#include "app/action/color_layout.hpp"
#include "app/helper/preset.hpp"
#include "app/preset/color_layout.hpp"
#include <algorithm>

namespace VTX::App::Action::ColorLayout
{

	void Change::execute( const Entity p_e, const Index p_index, const Util::Color::Rgba & p_color )
	{
		Helper::Preset::checkEditable( p_e );
		REG().patch<App::Preset::ColorLayout>(
			p_e,
			[ p_index, p_color ]( App::Preset::ColorLayout & p_layout )
			{
				assert( p_index >= 0 && p_index < App::Preset::COLOR_LAYOUT_SIZE );
				p_layout.colors[ p_index ] = p_color;
			} );
	}

	void ChangeAll::execute( const Entity p_e, const App::Preset::ColorLayoutArray & p_colors )
	{
		Helper::Preset::checkEditable( p_e );
		REG().patch<App::Preset::ColorLayout>(
			p_e, [ p_colors ]( App::Preset::ColorLayout & p_layout ) { p_layout.colors = p_colors; } );
	}

	void Randomize::execute( const Entity p_e )
	{
		Helper::Preset::checkEditable( p_e );
		REG().patch<App::Preset::ColorLayout>(
			p_e,
			[]( App::Preset::ColorLayout & p_layout )
			{ std::ranges::generate( p_layout.colors, [] { return Util::Color::Rgba::random(); } ); } );
	}

} // namespace VTX::App::Action::ColorLayout
