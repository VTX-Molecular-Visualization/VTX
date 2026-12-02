#pragma once

#include "ui/qt/widget/transform.hpp"
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPointer>
#include <QVBoxLayout>
#include <QWidget>
#include <app/ecs.hpp>
#include <core/struct/topology.hpp>
#include <string>
#include <util/event_hub.hpp>
#include <vector>

namespace VTX::UI::QT::Widget
{
	/**
	 * @brief Widget displaying the current selection.
	 */
	class Selection : public QWidget
	{
	  public:
		/**
		 * @brief Constructor.
		 */
		Selection( QWidget * p_parent = nullptr );

	  private:
		/**
		 * @brief Main layout.
		 */
		QPointer<QVBoxLayout> _layout;

		/**
		 * @brief List of select items.
		 */
		QPointer<QListWidget> _list;

		/**
		 * @brief Display all full selected system transforms.
		 */
		QPointer<Widget::Transform> _transform;

		/**
		 * @brief Name edition.
		 */
		QPointer<QPlainTextEdit> _textName;

		/**
		 * @brief Currently selected entities.
		 */
		std::vector<Entity> _entities;

		struct PropertyField
		{
			QPointer<QLineEdit>			edit;
			Core::Struct::E_SYSTEM_ITEM scope;
			Index						index;
			std::string					name;
		};

		Entity					   _propertySystem = InvalidEntity;
		std::vector<PropertyField> _propertyFields;

		void _addPropertyGroup( const QString &, Entity, Core::Struct::E_SYSTEM_ITEM, Index );
		void _propertyUpdated( Registry &, Entity );

		/**
		 * @brief Transform updated.
		 */
		void _transformUpdated( Registry &, Entity );

		/**
		 * @brief Metadata updated.
		 */
		void _metadataUpdated( Registry &, Entity );

		/**
		 * @brief Refresh from app.
		 */
		VTX::Util::EventHub::ScopedConnection _connTransformChanged;
		VTX::Util::EventHub::ScopedConnection _connMetadataChanged;
		VTX::Util::EventHub::ScopedConnection _connPropertyChanged;
	};
} // namespace VTX::UI::QT::Widget
