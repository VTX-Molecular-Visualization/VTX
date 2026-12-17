#pragma once

#include "ui/qt/widget/tree/base_tree_presets.hpp"
#include <app/preset/representation.hpp>
#include <memory>

namespace VTX::UI::QT::Widget::Tree
{

	class RepresentationPresets : public Widget::Tree::BaseTreePreset<App::Preset::Representation>
	{
	  public:
		RepresentationPresets( QWidget * const p_parent ) : BaseTreePreset<App::Preset::Representation>( p_parent )
		{
			addTopLevelItem( std::make_unique<QTreeWidgetItem>( QStringList() << "Representations" ).release() );
			topLevelItem( 0 )->setIcon( 0, STYLE().iconFromCodepoint( Style::Icons::REPRESENTATION ) );
			_addGroups();
			_restoreExpansionState( SETTING_KEY_REPRESENTATION_PRESETS_EXPANDED );
		}
	};

} // namespace VTX::UI::QT::Widget::Tree
