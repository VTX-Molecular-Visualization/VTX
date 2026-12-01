#pragma once

#include "ui/qt/widget/transform.hpp"
#include <QPointer>
#include <QVBoxLayout>
#include <QWidget>
#include <app/ecs.hpp>
#include <util/event_hub.hpp>

namespace VTX::UI::QT::Widget
{
	class Mesh : public QWidget
	{
	  public:
		Mesh( Entity, QWidget * p_parent = nullptr );

	  private:
		const Entity _entity;

		QPointer<QVBoxLayout> _layout;
		QPointer<Transform>	  _transform;

		VTX::Util::EventHub::ScopedConnection _connTransformChanged;

		void _setTransform();
		void _transformUpdated( Registry &, Entity );
	};
} // namespace VTX::UI::QT::Widget
