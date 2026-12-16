#include "ui/qt/widget/selection.hpp"
#include "ui/qt/helper.hpp"
#include <QDesktopServices>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QMenu>
#include <QPoint>
#include <QSignalBlocker>
#include <QUrl>
#include <algorithm>
#include <app/action/property.hpp>
#include <app/action/system.hpp>
#include <app/helper/property.hpp>
#include <app/helper/scene.hpp>
#include <app/helper/system.hpp>
#include <app/services.hpp>
#include <app/system/selection.hpp>
#include <core/struct/property.hpp>
#include <core/struct/topology.hpp>
#include <io/metadata.hpp>
#include <io/reader.hpp>
#include <map>
#include <optional>
#include <string>
#include <util/action_manager.hpp>
#include <util/chrono.hpp>
#include <util/logger.hpp>

namespace VTX::UI::QT::Widget
{
	namespace
	{
		constexpr int MAX_SELECTION_LIST_LINE_NB = 100;

		void _addSelectionLine( QListWidget & p_list, const QString & p_text )
		{
			if ( p_list.count() < MAX_SELECTION_LIST_LINE_NB )
			{
				p_list.addItem( p_text );
			}
			else if ( p_list.count() == MAX_SELECTION_LIST_LINE_NB )
			{
				p_list.item( MAX_SELECTION_LIST_LINE_NB - 1 )->setText( "..." );
			}
		}
	} // namespace

	void Selection::_addPropertyGroup(
		const QString &					  p_title,
		const Entity					  p_system,
		const Core::Struct::E_SYSTEM_ITEM p_scope,
		const Index						  p_index
	)
	{
		const std::map<std::string, Core::Struct::PropertyValue> values
			= App::Helper::Property::getValues( p_system, p_scope, p_index );
		if ( values.empty() )
		{
			return;
		}

		auto * const groupBox = Helper::makeQObject<QGroupBox>( p_title, this );
		auto * const layout	  = Helper::makeQObject<QFormLayout>( groupBox );
		layout->setRowWrapPolicy( QFormLayout::WrapAllRows );

		for ( const auto & [ propertyName, value ] : values )
		{
			const std::string name = propertyName;
			auto * const	  edit = Helper::makeQObject<QLineEdit>( Helper::toQString( value ), groupBox );
			layout->addRow( QString::fromStdString( name ), edit );

			connect(
				edit,
				&QLineEdit::editingFinished,
				this,
				[ edit, p_system, p_scope, p_index, name ]()
				{
					if ( not edit->isModified() )
					{
						return;
					}
					edit->setModified( false );

					const std::optional<Core::Struct::PropertyValue> current
						= App::Helper::Property::getValue( p_system, p_scope, p_index, name );
					if ( not current )
					{
						return;
					}

					const std::optional<Core::Struct::PropertyValue> value
						= Helper::toPropertyValue( edit->text(), *current );
					if ( not value )
					{
						VTX_ERROR( "Invalid value \"{}\" for property \"{}\"", edit->text().toStdString(), name );
						edit->setText( Helper::toQString( *current ) );
						return;
					}

					App::ACTION().execute<App::Action::Property::SetValue>( p_system, p_scope, p_index, name, *value );
				}
			);

			_propertyFields.push_back( PropertyField { edit, p_scope, p_index, name } );
		}

		_layout->addWidget( groupBox );
	}

	Selection::Selection( QWidget * const p_parent ) : QWidget( p_parent )
	{
		const Util::ScopedChrono timer( "QT::Widget::Selection::Selection" );

		using namespace App;
		using namespace Core::Struct;

		_layout = Helper::makeQObject<QVBoxLayout>( this );
		_layout->setContentsMargins( 0, 0, 0, 0 );
		setLayout( _layout );

		_list = Helper::makeQObject<QListWidget>( this );
		_layout->addWidget( _list );

		auto &	   reg					= REG();
		const auto entities				= reg.view<App::System::Selection>();
		Entity	   editableSystemEntity = InvalidEntity;
		Entity	   selectedSystemEntity = InvalidEntity;
		Index	   selectedSystemCount	= 0;

		for ( const Entity entity : entities )
		{
			const auto & selection = reg.get<App::System::Selection>( entity );
			if ( selection.atoms.none() )
			{
				continue;
			}

			selectedSystemEntity = entity;
			selectedSystemCount++;
			if ( App::Helper::System::getSelectionState( { entity, E_SYSTEM_ITEM::SYSTEM } )
				 == App::System::E_SELECTION_STATE::FULL )
			{
				editableSystemEntity = entity;
			}
		}

		const bool showEditableSystemFields = selectedSystemCount == 1 && editableSystemEntity != InvalidEntity;

		if ( showEditableSystemFields )
		{
			const auto & metadata  = reg.get<IO::Metadata>( editableSystemEntity );
			const auto & transform = reg.get<Util::Math::Transform>( editableSystemEntity );

			// Name.
			_textName = Helper::makeQObject<QPlainTextEdit>( QString::fromStdString( metadata.name ), this );
			_textName->setPlaceholderText( "No name" );
			_textName->setLineWrapMode( QPlainTextEdit::WidgetWidth );
			_textName->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Fixed );
			_textName->setFixedHeight( _textName->fontMetrics().lineSpacing() * 4 );
			_layout->addWidget( _textName );

			connect( _textName,
					 &QPlainTextEdit::textChanged,
					 this,
					 [ this, editableSystemEntity ]()
					 {
						 App::ACTION().execute<App::Action::System::SetName>( editableSystemEntity,
																			  _textName->toPlainText().toStdString() );
					 } );

			// PDB.
			_layout->addWidget( Helper::makeQObject<QLabel>(
				QString( "PDB: %1" ).arg( QString::fromStdString( metadata.pdbIDCode ) ), this ) );

			// Path.
			const QUrl parentFolderUrl
				= QUrl::fromLocalFile( QString::fromStdString( metadata.path.parent_path().string() ) );
			auto * labelFile = Helper::makeQObject<QLabel>(
				QString( "File: %1" ).arg( QString::fromStdString( metadata.path.filename().string() ) ), this );
			labelFile->setWordWrap( true );
			labelFile->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Preferred );
			labelFile->setToolTip( QString::fromStdString( metadata.path.generic_string() ) );
			labelFile->setCursor( Qt::WhatsThisCursor );
			labelFile->setContextMenuPolicy( Qt::CustomContextMenu );
			connect( labelFile,
					 &QLabel::customContextMenuRequested,
					 this,
					 [ labelFile, parentFolderUrl ]( const QPoint & p_pos )
					 {
						 QMenu menu( labelFile );
						 menu.addAction( "Show in explorer",
										 labelFile,
										 [ parentFolderUrl ]() { QDesktopServices::openUrl( parentFolderUrl ); } );
						 menu.exec( labelFile->mapToGlobal( p_pos ) );
					 } );
			_layout->addWidget( labelFile );

			// Transform.
			auto * groupBoxTransform = Helper::makeQObject<QGroupBox>( "Transform", this );
			auto * layout			 = Helper::makeQObject<QVBoxLayout>( groupBoxTransform );

			_transform
				= Helper::makeQObject<Transform>( this, Transform::E_FLAG::POSITION | Transform::E_FLAG::ROTATION );
			_transform->setTransform( transform );

			connect( _transform,
					 &Transform::positionChanged,
					 [ editableSystemEntity ]( const Vec3f & p_position )
					 { App::ACTION().execute<App::Action::System::SetPosition>( editableSystemEntity, p_position ); } );
			connect( _transform,
					 &Transform::rotationChanged,
					 [ editableSystemEntity ]( const Quatf & p_rotation )
					 { App::ACTION().execute<App::Action::System::SetRotation>( editableSystemEntity, p_rotation ); } );
			connect( _transform,
					 &Transform::scaleChanged,
					 [ editableSystemEntity ]( const Vec3f & p_scale )
					 { App::ACTION().execute<App::Action::System::SetScale>( editableSystemEntity, p_scale ); } );

			layout->addWidget( _transform );
			_layout->addWidget( groupBoxTransform );
		}

		Index countSystem  = 0;
		Index countChain   = 0;
		Index countResidue = 0;
		Index countAtom	   = 0;

		// Add selected items.
		// TODO: optimize.
		for ( auto entity : entities )
		{
			const auto & topology  = reg.get<Core::Struct::Topology>( entity );
			const auto & selection = reg.get<App::System::Selection>( entity );
			if ( selection.atoms.none() )
			{
				continue;
			}

			_entities.push_back( entity );

			const auto & metadata = reg.get<IO::Metadata>( entity );

			const QString systemName = QString::fromStdString( App::Helper::Scene::getSystemName( metadata ) );

			const auto systemState = App::Helper::System::getSelectionState( { entity, E_SYSTEM_ITEM::SYSTEM } );
			if ( systemState == App::System::E_SELECTION_STATE::FULL )
			{
				countSystem++;
				countChain += topology.getChainCount();
				countResidue += topology.getResidueCount();
				countAtom += topology.getAtomCount();

				_addSelectionLine( *_list, systemName );

				continue;
			}
			else if ( systemState == App::System::E_SELECTION_STATE::NONE )
			{
				continue;
			}
			countSystem++;

			// Chains.
			for ( Index chain = 0; chain < topology.getChainCount(); ++chain )
			{
				const QString chainName = QString::fromStdString( topology.getChainName( chain ) );
				const auto	  chainState
					= App::Helper::System::getSelectionState( { entity, E_SYSTEM_ITEM::CHAIN, chain } );
				if ( chainState == App::System::E_SELECTION_STATE::FULL )
				{
					countChain++;
					countResidue += topology.getChainResidueCount( chain );
					countAtom += topology.getChainAtomCount( chain );
					_addSelectionLine( *_list, systemName + "/" + chainName );
					continue;
				}
				else if ( chainState == App::System::E_SELECTION_STATE::NONE )
				{
					continue;
				}
				countChain++;

				// Residues.
				for ( Index residue : topology.getChainResidueRange( chain ) )
				{
					const Index	  originalResidueId = topology.getResidueOriginalId( residue );
					const QString residueName		= QString::fromStdString( topology.getResidueName( residue ) )
													  + QString::number( originalResidueId );
					const auto	  residueState
						= App::Helper::System::getSelectionState( { entity, E_SYSTEM_ITEM::RESIDUE, residue } );
					if ( residueState == App::System::E_SELECTION_STATE::FULL )
					{
						countResidue++;
						countAtom += topology.getResidueAtomCount( residue );
						_addSelectionLine( *_list, systemName + "/" + chainName + "/" + residueName );
						continue;
					}
					else if ( residueState == App::System::E_SELECTION_STATE::NONE )
					{
						continue;
					}
					countResidue++;

					// Atoms.
					for ( Index atom : topology.getResidueAtomRange( residue ) )
					{
						if ( App::Helper::System::getSelectionState( { entity, E_SYSTEM_ITEM::ATOM, atom } )
							 == App::System::E_SELECTION_STATE::FULL )
						{
							countAtom++;
							auto originalIndex = topology.getAtomOriginalIndex( atom );
							_addSelectionLine(
								*_list,
								systemName + "/" + chainName + "/" + residueName + "/"
									+ QString::fromStdString( topology.getAtomName( atom ) )
									+ ( originalIndex ? QString( ":%1" ).arg( originalIndex.value() ) : "" ) );
						}
					}
				}
			}
		}

		// Display counters.
		if ( countSystem > 1 )
		{
			_layout->addWidget( Helper::makeQObject<QLabel>(
				QString( "Systems: %1" ).arg( VTX::UI::QT::Helper::formatNumber( countSystem ) ), this ) );
		}
		_layout->addWidget( Helper::makeQObject<QLabel>(
			QString( "Chains: %1" ).arg( VTX::UI::QT::Helper::formatNumber( countChain ) ), this ) );
		_layout->addWidget( Helper::makeQObject<QLabel>(
			QString( "Residues: %1" ).arg( VTX::UI::QT::Helper::formatNumber( countResidue ) ), this ) );
		_layout->addWidget( Helper::makeQObject<QLabel>(
			QString( "Atoms: %1" ).arg( VTX::UI::QT::Helper::formatNumber( countAtom ) ), this ) );

		// Properties.
		if ( selectedSystemCount == 1 && reg.all_of<Core::Struct::Property>( selectedSystemEntity ) )
		{
			const auto & topology  = reg.get<Core::Struct::Topology>( selectedSystemEntity );
			const auto & atoms	   = reg.get<App::System::Selection>( selectedSystemEntity ).atoms;
			const size_t atomCount = atoms.count();
			const Index	 firstAtom = static_cast<Index>( *atoms.begin() );
			const Index	 residue   = topology.getAtomResidueIndex( firstAtom );

			_propertySystem = selectedSystemEntity;

			if ( atomCount == 1 )
			{
				_addPropertyGroup( "Atom properties", selectedSystemEntity, E_SYSTEM_ITEM::ATOM, firstAtom );
			}

			if ( atomCount == topology.getResidueAtomCount( residue )
				 && atoms.test( topology.getResidueAtomRange( residue ) ) )
			{
				_addPropertyGroup( "Residue properties", selectedSystemEntity, E_SYSTEM_ITEM::RESIDUE, residue );
			}
		}

		// Connect.
		_connTransformChanged
			= App::REG().on_update<Util::Math::Transform>().connect<&Selection::_transformUpdated>( this );
		_connMetadataChanged = App::REG().on_update<IO::Metadata>().connect<&Selection::_metadataUpdated>( this );
		_connPropertyChanged
			= App::REG().on_update<Core::Struct::Property>().connect<&Selection::_propertyUpdated>( this );
	}

	void Selection::_propertyUpdated( Registry &, const Entity p_entity )
	{
		if ( p_entity != _propertySystem )
		{
			return;
		}

		for ( const PropertyField & field : _propertyFields )
		{
			if ( not field.edit || ( field.edit->hasFocus() && field.edit->isModified() ) )
			{
				continue;
			}

			const std::optional<Core::Struct::PropertyValue> value
				= App::Helper::Property::getValue( p_entity, field.scope, field.index, field.name );
			if ( not value )
			{
				continue;
			}

			const QSignalBlocker blocker( field.edit );
			field.edit->setText( Helper::toQString( *value ) );
		}
	}

	void Selection::_transformUpdated( Registry & p_reg, const Entity p_entity )
	{
		if ( not _transform || std::ranges::find( _entities, p_entity ) == _entities.end() )
		{
			return;
		}

		const QSignalBlocker blocker( _transform );
		const auto &		 transform = p_reg.get<Util::Math::Transform>( p_entity );
		_transform->setTransform( transform );
	}

	void Selection::_metadataUpdated( Registry & p_reg, const Entity p_entity )
	{
		if ( not _textName || std::ranges::find( _entities, p_entity ) == _entities.end() )
		{
			return;
		}

		const auto &  metadata = p_reg.get<IO::Metadata>( p_entity );
		const QString name	   = QString::fromStdString( metadata.name );
		if ( _textName->toPlainText() == name )
		{
			return;
		}

		const QSignalBlocker blocker( _textName );
		_textName->setPlainText( name );
	}
} // namespace VTX::UI::QT::Widget
