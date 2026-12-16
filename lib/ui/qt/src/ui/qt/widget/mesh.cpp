#include "ui/qt/widget/mesh.hpp"
#include "ui/qt/helper.hpp"
#include <QGroupBox>
#include <QLabel>
#include <QSignalBlocker>
#include <app/action/system.hpp>
#include <app/generic/name.hpp>
#include <app/services.hpp>
#include <core/struct/mesh.hpp>
#include <util/action_manager.hpp>
#include <util/math/transform.hpp>

namespace VTX::UI::QT::Widget
{
	Mesh::Mesh( const Entity p_entity, QWidget * const p_parent ) : QWidget( p_parent ), _entity( p_entity )
	{
		_layout = Helper::makeQObject<QVBoxLayout>( this );
		_layout->setContentsMargins( 0, 0, 0, 0 );

		const auto & reg  = App::REG();
		const auto & mesh = reg.get<Core::Struct::Mesh>( _entity );

		auto * labelName
			= Helper::makeQObject<QLabel>( QString::fromStdString( reg.get<App::Generic::Name>( _entity ).name ), this );
		labelName->setWordWrap( true );
		labelName->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Preferred );
		_layout->addWidget( labelName );

		_layout->addWidget( Helper::makeQObject<QLabel>(
			QString( "Vertices: %1" ).arg( Helper::formatNumber( mesh.vertices.size() ) ), this
		) );
		_layout->addWidget( Helper::makeQObject<QLabel>(
			QString( "Triangles: %1" ).arg( Helper::formatNumber( mesh.indices.size() / 3 ) ), this
		) );

		auto * groupBoxTransform = Helper::makeQObject<QGroupBox>( "Transform", this );
		auto * layoutTransform	 = Helper::makeQObject<QVBoxLayout>( groupBoxTransform );
		_transform				 = Helper::makeQObject<Transform>( this );
		layoutTransform->addWidget( _transform );
		_layout->addWidget( groupBoxTransform );

		connect( _transform,
				 &Transform::positionChanged,
				 [ this ]( const Vec3f & p_position )
				 { App::ACTION().execute<App::Action::System::SetPosition>( _entity, p_position ); } );
		connect( _transform,
				 &Transform::rotationChanged,
				 [ this ]( const Quatf & p_rotation )
				 { App::ACTION().execute<App::Action::System::SetRotation>( _entity, p_rotation ); } );
		connect( _transform,
				 &Transform::scaleChanged,
				 [ this ]( const Vec3f & p_scale )
				 { App::ACTION().execute<App::Action::System::SetScale>( _entity, p_scale ); } );

		_connTransformChanged
			= App::REG().on_update<VTX::Util::Math::Transform>().connect<&Mesh::_transformUpdated>( this );

		_setTransform();
	}

	void Mesh::_setTransform()
	{
		const QSignalBlocker blocker( _transform );
		_transform->setTransform( App::REG().get<VTX::Util::Math::Transform>( _entity ) );
	}

	void Mesh::_transformUpdated( Registry &, const Entity p_entity )
	{
		if ( p_entity != _entity )
		{
			return;
		}

		_setTransform();
	}
} // namespace VTX::UI::QT::Widget
