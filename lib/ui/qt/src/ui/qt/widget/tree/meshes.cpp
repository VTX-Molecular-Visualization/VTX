#include "ui/qt/widget/tree/meshes.hpp"
#include "ui/qt/selection_manager.hpp"
#include "ui/qt/services.hpp"
#include "ui/qt/style/icons.hpp"
#include "ui/qt/style/style_manager.hpp"
#include <QStringList>
#include <QTreeWidgetItem>
#include <QVariant>
#include <app/events.hpp>
#include <app/generic/name.hpp>
#include <app/services.hpp>
#include <core/struct/mesh.hpp>
#include <memory>
#include <util/event_hub.hpp>

namespace VTX::UI::QT::Widget::Tree
{
	Meshes::Meshes( QWidget * const p_parent ) : BaseTree( p_parent )
	{
		addTopLevelItem( std::make_unique<QTreeWidgetItem>( QStringList() << "Meshes" ).release() );
		topLevelItem( 0 )->setIcon( 0, STYLE().iconFromCodepoint( Style::Icons::MESH ) );
		topLevelItem( 0 )->setFlags( topLevelItem( 0 )->flags() & ~Qt::ItemIsSelectable );

		_meshLoadConnection		 = App::HUB().connect<App::Events::MeshLoad, &Meshes::_onMeshLoad>( this );
		_meshDestroyedConnection = App::REG().on_destroy<Core::Struct::Mesh>().connect<&Meshes::_onMeshDestroy>( this );

		_refreshVisibility();
	}

	void Meshes::_onMeshLoad( const App::Events::MeshLoad & p_event )
	{
		const Entity mesh = p_event.mesh;
		if ( _entityToItemMap.contains( mesh ) )
		{
			return;
		}

		const auto & name = App::REG().get<App::Generic::Name>( mesh );

		auto ownedItem = std::make_unique<QTreeWidgetItem>( QStringList() << QString::fromStdString( name.name ) );
		QTreeWidgetItem * const item = ownedItem.get();
		item->setData( 0, Qt::UserRole, QVariant::fromValue( mesh ) );

		topLevelItem( 0 )->addChild( ownedItem.release() );
		topLevelItem( 0 )->setExpanded( true );
		_entityToItemMap.emplace( mesh, item );
		_refreshVisibility();
		updateGeometry();
	}

	void Meshes::_onMeshDestroy( Registry &, const Entity p_mesh )
	{
		const auto it = _entityToItemMap.find( p_mesh );
		if ( it == _entityToItemMap.end() )
		{
			return;
		}

		auto * const item = it->second;
		if ( item->isSelected() )
		{
			SELECTION().clear( E_SELECTION_GROUP::MESH );
		}

		auto * const parent = item->parent();
		std::unique_ptr<QTreeWidgetItem> { parent->takeChild( parent->indexOfChild( item ) ) }.reset();
		_entityToItemMap.erase( it );
		_refreshVisibility();
		updateGeometry();
	}

	void Meshes::_refreshVisibility() { setVisible( topLevelItem( 0 )->childCount() > 0 ); }
} // namespace VTX::UI::QT::Widget::Tree
