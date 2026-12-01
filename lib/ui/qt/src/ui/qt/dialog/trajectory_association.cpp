#include "ui/qt/dialog/trajectory_association.hpp"
#include "ui/qt/helper.hpp"
#include <QDialogButtonBox>
#include <QPushButton>
#include <QVariant>
#include <app/action/io.hpp>
#include <app/ecs.hpp>
#include <app/helper/trajectory.hpp>
#include <app/services.hpp>
#include <core/struct/trajectory.hpp>
#include <io/metadata.hpp>
#include <qboxlayout.h>
#include <util/action_manager.hpp>

Q_DECLARE_METATYPE( VTX::Entity ) // used to allow QVariant conversion

namespace VTX::UI::QT::Dialog
{
	TrajectoryAssociation::TrajectoryAssociation( FilePath p_path ) : _path( std::move( p_path ) )
	{
		setWindowTitle( "Assign structure" );

		auto * layoutCacheRadio = Helper::makeQObject<QVBoxLayout>( this );
		layoutCacheRadio->setSizeConstraint( QLayout::SetFixedSize );

		_cbSystem = Helper::makeQObject<QComboBox>( this );

		const auto systems = App::REG().view<Core::Struct::Trajectory, IO::Metadata>();
		for ( const auto it_entity : systems )
		{
			if ( App::Helper::Trajectory::hasMultiFrameTrajectory( it_entity ) )
			{
				continue;
			}

			const auto & metadata = systems.get<IO::Metadata>( it_entity );

			const QString systemName = ( metadata.pdbIDCode == IO::PDB_ID_CODE_DEFAULT )
										   ? QString::fromStdString( metadata.path.stem().string() )
										   : QString::fromStdString( metadata.pdbIDCode );

			_cbSystem->addItem( systemName, QVariant::fromValue( it_entity ) );
		}
		_cbSystem->addItem( "New structure", QVariant::fromValue( VTX::Entity( entt::null ) ) );

		_cbSystem->setCurrentIndex( 0 );
		layoutCacheRadio->addWidget( _cbSystem.data() );
		QDialogButtonBox * buttonBox = Helper::makeQObject<QDialogButtonBox>(
			QDialogButtonBox::StandardButton::Cancel | QDialogButtonBox::StandardButton::Open, this );
		layoutCacheRadio->addWidget( buttonBox );

		connect( buttonBox, &QDialogButtonBox::accepted, this, &QDialog::accept );
		connect( buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject );

		connect( this,
				 &QDialog::accepted,
				 [ this ]()
				 {
					 Entity entity = _cbSystem->currentData().value<Entity>();
					 if ( entity == entt::null )
					 {
						 App::ACTION().execute<App::Action::IO::LoadSystem>( _path );
					 }
					 else
					 {
						 App::ACTION().execute<App::Action::IO::AssociateTrajectory>( _path, entity );
					 }
				 } );
	}

} // namespace VTX::UI::QT::Dialog
