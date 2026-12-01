#include "ui/qt/dialog/import_properties.hpp"
#include "ui/qt/helper.hpp"
#include <QVBoxLayout>
#include <QVariant>
#include <app/ecs.hpp>
#include <app/helper/scene.hpp>
#include <app/services.hpp>
#include <io/metadata.hpp>

namespace VTX::UI::QT::Dialog
{
	ImportProperties::ImportProperties( const FilePath & p_path ) : _document( Util::Json::read( p_path ) )
	{
		setWindowTitle( "Import properties" );

		auto * const layout = Helper::makeQObject<QVBoxLayout>( this );

		_cbSystem = Helper::makeQObject<QComboBox>( this );

		const auto systems = App::REG().view<IO::Metadata>();
		for ( const auto entity : systems )
		{
			_cbSystem->addItem(
				QString::fromStdString( App::Helper::Scene::getSystemName( systems.get<IO::Metadata>( entity ) ) ),
				QVariant::fromValue( entity )
			);
		}

		layout->addWidget( _cbSystem.data() );
	}
} // namespace VTX::UI::QT::Dialog
