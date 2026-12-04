#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>
#include <QVariant>
#include <app/ecs.hpp>
#include <app/events.hpp>
#include <app/helper/scene.hpp>
#include <app/helper/trajectory.hpp>
#include <app/services.hpp>
#include <core/struct/topology.hpp>
#include <io/metadata.hpp>
#include <tool/structalign/actions/align.hpp>
#include <tool/structalign/backend/align.hpp>
#include <tool/structalign/shared.hpp>
#include <tool/structalign/ui/qt/screen_form.hpp>
#include <ui/qt/helper.hpp>
#include <util/action_manager.hpp>
#include <util/ecs.hpp>

Q_DECLARE_METATYPE( VTX::Entity ) // used to allow QVariant conversion

namespace VTX::Tool::Structalign::ui
{
	namespace
	{
		constexpr const char * PLACEHOLDER_NOT_ENOUGH_SYSTEMS = "At least two systems are required";

		QString systemDisplayName( const Entity p_system )
		{
			const IO::Metadata * const metadata = App::REG().try_get<IO::Metadata>( p_system );
			if ( metadata == nullptr )
			{
				return QString( "System %1" ).arg( static_cast<uint>( entt::to_integral( p_system ) ) );
			}

			if ( metadata->pdbIDCode != IO::PDB_ID_CODE_DEFAULT )
			{
				return QString::fromStdString( metadata->pdbIDCode );
			}
			if ( not metadata->name.empty() )
			{
				return QString::fromStdString( metadata->name );
			}
			return QString::fromStdString( metadata->path.stem().string() );
		}

		Entity currentEntity( const QComboBox & p_cb )
		{
			if ( p_cb.currentIndex() < 0 )
			{
				return InvalidEntity;
			}
			return p_cb.currentData().value<Entity>();
		}

		int indexOf( const QComboBox & p_cb, const Entity p_system )
		{ return p_cb.findData( QVariant::fromValue<Entity>( p_system ) ); }
	} // namespace

	ScreenForms::ScreenForms( QWidget * const p_parent, StructureAlignmentParameters & p_parameters ) :
		_parameters( &p_parameters )
	{
		_setupUi( p_parent );
		_populate();
		_applyDefaultSelection();
		_setupSlots();
	}

	void ScreenForms::_setupUi( QWidget * const p_parent )
	{
		QVBoxLayout * const mainLayout = VTX::UI::QT::Helper::makeQObject<QVBoxLayout>( p_parent );

		QLabel * const title = VTX::UI::QT::Helper::makeQObject<QLabel>( "Structure Alignment", p_parent );
		{
			QFont font = title->font();
			font.setPointSize( font.pointSize() + 4 );
			font.setBold( true );
			title->setFont( font );
		}
		mainLayout->addWidget( title );

		QLabel * const subtitle = VTX::UI::QT::Helper::makeQObject<QLabel>(
			"Only the CE alignment algorithm is currently supported", p_parent
		);
		{
			QFont font = subtitle->font();
			font.setItalic( true );
			subtitle->setFont( font );
		}
		subtitle->setWordWrap( true );
		mainLayout->addWidget( subtitle );
		mainLayout->addSpacing( 10 );

		QFormLayout * const formLayout = VTX::UI::QT::Helper::makeChildLayout<QFormLayout>( *mainLayout );
		formLayout->setFieldGrowthPolicy( QFormLayout::AllNonFixedFieldsGrow );

		const auto addSystemRow = [ & ]( const char * p_label, QPointer<QComboBox> & p_cb, QPointer<QCheckBox> & p_chk )
		{
			p_cb = VTX::UI::QT::Helper::makeQObject<QComboBox>( p_parent );
			p_cb->setPlaceholderText( PLACEHOLDER_NOT_ENOUGH_SYSTEMS );
			p_cb->setSizeAdjustPolicy( QComboBox::AdjustToMinimumContentsLengthWithIcon );

			p_chk = VTX::UI::QT::Helper::makeQObject<QCheckBox>( "Include water", p_parent );
			p_chk->setChecked( false );

			formLayout->addRow( VTX::UI::QT::Helper::makeQObject<QLabel>( p_label, p_parent ), p_cb.data() );
			formLayout->addRow( QString(), p_chk.data() );
		};

		addSystemRow( "Static System", _cbStatic, _chkStaticWater );
		addSystemRow( "Mobile System", _cbMobile, _chkMobileWater );

		mainLayout->addSpacing( 10 );
		_buttonStart = VTX::UI::QT::Helper::makeQObject<QPushButton>( "Start Alignment", p_parent );
		{
			QFont font = _buttonStart->font();
			font.setPointSize( font.pointSize() + 2 );
			_buttonStart->setFont( font );
		}
		mainLayout->addWidget( _buttonStart );
		mainLayout->addSpacing( 10 );
		_dynamicMessage = VTX::UI::QT::Helper::makeQObject<QLabel>( "", p_parent );
		mainLayout->addWidget( _dynamicMessage );

		mainLayout->addStretch( 1 );
	}

	void ScreenForms::_setupSlots()
	{
		// currentIndexChanged also fires on programmatic changes : every programmatic change in this class is done
		// under a QSignalBlocker so that this slot only handles user-driven changes.
		QObject::connect(
			_cbStatic.data(),
			&QComboBox::currentIndexChanged,
			_cbStatic.data(),
			[ this ]( int ) { _onSelectionChanged( *_cbStatic, *_cbMobile, _parameters->staticSystem.system ); }
		);
		QObject::connect(
			_cbMobile.data(),
			&QComboBox::currentIndexChanged,
			_cbMobile.data(),
			[ this ]( int ) { _onSelectionChanged( *_cbMobile, *_cbStatic, _parameters->mobileSystem.system ); }
		);

		QObject::connect(
			_chkStaticWater.data(),
			&QCheckBox::toggled,
			_chkStaticWater.data(),
			[ this ]( bool p_checked ) { _parameters->staticSystem.includeSolvent = p_checked; }
		);
		QObject::connect(
			_chkMobileWater.data(),
			&QCheckBox::toggled,
			_chkMobileWater.data(),
			[ this ]( bool p_checked ) { _parameters->mobileSystem.includeSolvent = p_checked; }
		);
		QObject::connect(
			_buttonStart.data(), &QPushButton::pressed, _buttonStart.data(), [ this ]() { _onAlignButtonPushed(); }
		);

		_systemLoadConnection = App::HUB().connect<App::Events::SystemLoad, &ScreenForms::_onSystemLoad>( this );
		_systemDestroyedConnection
			= App::HUB().connect<App::Events::SystemDestroyed, &ScreenForms::_onSystemDestroyed>( this );
		_metadataUpdatedConnection
			= App::REG().on_update<IO::Metadata>().connect<&ScreenForms::_onMetadataUpdate>( this );
	}

	void ScreenForms::_populate()
	{
		const QSignalBlocker blockStatic( _cbStatic.data() );
		const QSignalBlocker blockMobile( _cbMobile.data() );

		_cbStatic->clear();
		_cbMobile->clear();
		for ( const Entity system : App::Helper::Scene::getAllSystems() )
		{
			if ( App::Helper::Trajectory::hasMultiFrameTrajectory( system ) )
			{
				// We currently don't support system with a trajectory in it.
				// This rises up to much questions : Do we want to align first frames and apply resulting transform on
				// every frame ? Do we want to align pairs of frames from both trajectories ? Do we want to average
				// residue position over the all trajectories ? Instead we limit the alignments to single frame systems.
				continue;
			}
			const QString name = systemDisplayName( system );
			_cbStatic->addItem( name, QVariant::fromValue<Entity>( system ) );
			_cbMobile->addItem( name, QVariant::fromValue<Entity>( system ) );
		}
	}

	void ScreenForms::_applyDefaultSelection()
	{
		const QSignalBlocker blockStatic( _cbStatic.data() );
		const QSignalBlocker blockMobile( _cbMobile.data() );

		const bool enoughSystems = _cbStatic->count() >= 2;
		_cbStatic->setEnabled( enoughSystems );
		_cbMobile->setEnabled( enoughSystems );
		_buttonStart->setEnabled( enoughSystems );

		// Index -1 displays the placeholder text.
		_cbStatic->setCurrentIndex( enoughSystems ? 0 : -1 );
		_cbMobile->setCurrentIndex( enoughSystems ? 1 : -1 );

		_syncParameters();
	}

	void ScreenForms::_onSelectionChanged( QComboBox & p_changed, QComboBox & p_other, Entity & p_previousValue )
	{
		const Entity newValue = currentEntity( p_changed );
		if ( newValue != InvalidEntity and newValue == currentEntity( p_other ) )
		{
			// The user picked the other combobox's system : give the other combobox our previous one.
			const QSignalBlocker blockOther( &p_other );
			p_other.setCurrentIndex( indexOf( p_other, p_previousValue ) );
		}
		_syncParameters();
	}

	void ScreenForms::_syncParameters()
	{
		_parameters->staticSystem.system		 = currentEntity( *_cbStatic );
		_parameters->mobileSystem.system		 = currentEntity( *_cbMobile );
		_parameters->staticSystem.includeSolvent = _chkStaticWater->isChecked();
		_parameters->mobileSystem.includeSolvent = _chkMobileWater->isChecked();
	}

	void ScreenForms::_onSystemLoad( const App::Events::SystemLoad & p_event )
	{
		{
			const QSignalBlocker blockStatic( _cbStatic.data() );
			const QSignalBlocker blockMobile( _cbMobile.data() );

			const QString name = systemDisplayName( p_event.system );
			_cbStatic->addItem( name, QVariant::fromValue<Entity>( p_event.system ) );
			_cbMobile->addItem( name, QVariant::fromValue<Entity>( p_event.system ) );
		}

		// The comboboxes were disabled and we just reached the required amount of systems.
		if ( not _cbStatic->isEnabled() and _cbStatic->count() >= 2 )
		{
			_applyDefaultSelection();
		}
	}

	void ScreenForms::_onSystemDestroyed( const App::Events::SystemDestroyed & p_event )
	{
		// The entity is already destroyed in the registry at this point : only its handle can be used.
		const bool wasSelected
			= p_event.system == _parameters->staticSystem.system or p_event.system == _parameters->mobileSystem.system;
		{
			const QSignalBlocker blockStatic( _cbStatic.data() );
			const QSignalBlocker blockMobile( _cbMobile.data() );

			if ( const int idx = indexOf( *_cbStatic, p_event.system ); idx >= 0 )
			{
				_cbStatic->removeItem( idx );
			}
			if ( const int idx = indexOf( *_cbMobile, p_event.system ); idx >= 0 )
			{
				_cbMobile->removeItem( idx );
			}
		}

		if ( wasSelected )
		{
			_applyDefaultSelection();
		}
		else
		{
			_syncParameters(); // Selection is unchanged, but stay on the safe side.
		}
	}

	void ScreenForms::_onMetadataUpdate( Registry &, const Entity p_entity )
	{
		// Keep displayed names in sync when a system is renamed.
		const QString name = systemDisplayName( p_entity );
		for ( QComboBox * const cb : { _cbStatic.data(), _cbMobile.data() } )
		{
			if ( const int idx = indexOf( *cb, p_entity ); idx >= 0 )
			{
				cb->setItemText( idx, name );
			}
		}
	}

	void ScreenForms::_onAlignButtonPushed()
	{
		// Some sanity checks first
		using namespace App::Helper::Trajectory;
		if ( hasMultiFrameTrajectory( _parameters->mobileSystem.system )
			 or hasMultiFrameTrajectory( _parameters->staticSystem.system ) )
		{
			_dynamicMessage->setText( "Alignment on trajectory not supported." );
			return;
		}
		if ( getAvailableFrames( _parameters->mobileSystem.system ).getCount() == 0
			 or getAvailableFrames( _parameters->staticSystem.system ).getCount() == 0 )
		{
			_dynamicMessage->setText( "No position data." );
			return;
		}

		Core::Struct::FrameView mobileSystemPositions, staticSystemPositions;
		if ( not visitCurrentFrame(
				 _parameters->mobileSystem.system,
				 [ &mobileSystemPositions ]( Core::Struct::FrameView p_ ) { mobileSystemPositions = p_; }
			 ) )
		{
			_dynamicMessage->setText( QString( "Could not get position data from " ) + _cbMobile->currentText() );
			return;
		}
		if ( not visitCurrentFrame(
				 _parameters->staticSystem.system,
				 [ &staticSystemPositions ]( Core::Struct::FrameView p_ ) { staticSystemPositions = p_; }
			 ) )
		{
			_dynamicMessage->setText( QString( "Could not get position data from " ) + _cbStatic->currentText() );
			return;
		}
		// Sanity checks passed. We reset the error message to show the user that everything is gonna be alright.
		_dynamicMessage->setText( "" );

		const auto * const mobileTopolPtr
			= App::REG().try_get<Core::Struct::Topology>( _parameters->mobileSystem.system );

		const auto * const staticTopolPtr
			= App::REG().try_get<Core::Struct::Topology>( _parameters->staticSystem.system );

		const App::System::Visibility &mobileSystemVisibility
			= App::REG().get<App::System::Visibility>( _parameters->mobileSystem.system ),
			staticSystemVisibility = App::REG().get<App::System::Visibility>( _parameters->staticSystem.system );

		// Only CEAlign supported yet
		backend::Structure		   mobileStruct { _parameters->mobileSystem.system,
												  *mobileTopolPtr,
												  mobileSystemPositions,
												  mobileSystemVisibility,
												  _parameters->mobileSystem.includeSolvent };
		backend::Structure		   staticStruc { _parameters->staticSystem.system,
												 *staticTopolPtr,
												 staticSystemPositions,
												 staticSystemVisibility,
												 _parameters->staticSystem.includeSolvent };
		backend::CEAlignParameters ceAlignParams { .staticStructure = std::move( staticStruc ),
												   .mobileStructure = std::move( mobileStruct ) };

		App::ACTION().execute<Actions::Align>( std::move( ceAlignParams ) );
	}

} // namespace VTX::Tool::Structalign::ui
