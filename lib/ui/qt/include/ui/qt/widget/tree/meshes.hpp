#pragma once

#include "ui/qt/widget/tree/base_tree.hpp"
#include <unordered_map>
#include <util/ecs.hpp>
#include <util/event_hub.hpp>

class QTreeWidgetItem;

namespace VTX::App::Events
{
	struct MeshLoad;
} // namespace VTX::App::Events

namespace VTX::UI::QT::Widget::Tree
{
	class Meshes : public Widget::Tree::BaseTree<Meshes>
	{
	  public:
		Meshes( QWidget * p_parent );

	  private:
		std::unordered_map<Entity, QTreeWidgetItem *> _entityToItemMap;

		void _onMeshLoad( const App::Events::MeshLoad & );

		void _onMeshDestroy( Registry &, Entity );

		void _refreshVisibility();

		VTX::Util::EventHub::ScopedConnection _meshLoadConnection;
		VTX::Util::EventHub::ScopedConnection _meshDestroyedConnection;
	};

} // namespace VTX::UI::QT::Widget::Tree
