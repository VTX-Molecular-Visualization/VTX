#include "ui/qt/dock_widget/sequences.hpp"
#include "app/scene/color_layout.hpp"
#include "ui/qt/helper.hpp"
#include <app/events.hpp>
#include <app/preset/color_layout.hpp>
#include <app/services.hpp>
#include <app/system/selection.hpp>
#include <util/event_hub.hpp>

namespace VTX::UI::QT::DockWidget
{
	Sequences::Sequences( QWidget * const p_parent ) : BaseDockWidget( p_parent, "Sequence" )
	{
		setAllowedAreas( Qt::TopDockWidgetArea | Qt::BottomDockWidgetArea );

		_systemLoadConnection = App::HUB().connect<App::Events::SystemLoad, &Sequences::_onSystemLoad>( this );
		_systemDestroyedConnection
			= App::REG().on_destroy<Core::Struct::Topology>().connect<&Sequences::_onSystemDestroy>( this );

		// Refresh widget when selection changed.
		_selectionUpdatedConnection
			= App::REG().on_update<App::System::Selection>().connect<&Sequences::_onUpdateSelection>( this );

		// Refresh widget when colors changed.
		_colorLayoutConstructedConnection
			= App::REG().on_construct<App::Scene::ColorLayout>().connect<&Sequences::_onColorsChanged>( this );
		_colorLayoutUpdatedConnection
			= App::REG().on_update<App::Scene::ColorLayout>().connect<&Sequences::_onColorsChanged>( this );
		_colorPresetUpdatedConnection
			= App::REG().on_update<App::Preset::ColorLayout>().connect<&Sequences::_onColorsPresetChanged>( this );
	}

	void Sequences::_onSystemLoad( const App::Events::SystemLoad & p_e )
	{
		const auto entity		  = p_e.system;
		auto *	   sequenceWidget = Helper::makeQObject<Widget::Sequence>( entity, this );

		// Create Widget.
		assert( not _mapSequenceWidgets.contains( entity ) );
		_mapSequenceWidgets.emplace( entity, sequenceWidget );
		_layout->addWidget( sequenceWidget );
	}

	void Sequences::_onSystemDestroy( Registry & p_r, Entity p_e )
	{
		// Remove from map and delete widget.
		assert( _mapSequenceWidgets.contains( p_e ) );
		_mapSequenceWidgets[ p_e ]->hide();
		_mapSequenceWidgets[ p_e ]->deleteLater();
		_mapSequenceWidgets.erase( p_e );
	}

	void Sequences::_onUpdateSelection( Registry &, const Entity p_e )
	{
		assert( _mapSequenceWidgets.contains( p_e ) );
		_mapSequenceWidgets[ p_e ]->viewport()->update();
	}

	void Sequences::_onColorsChanged( Registry &, const Entity p_e )
	{
		for ( auto & [ _, w ] : _mapSequenceWidgets )
		{
			w->viewport()->update();
		}
	}

	void Sequences::_onColorsPresetChanged( Registry & p_reg, const Entity p_e )
	{
		const auto & colorLayout = App::ECS::getFirstComponent<App::Scene::ColorLayout>();

		if ( colorLayout.preset == p_e )
		{
			for ( auto & [ _, w ] : _mapSequenceWidgets )
			{
				w->viewport()->update();
			}
		}
	}

} // namespace VTX::UI::QT::DockWidget
