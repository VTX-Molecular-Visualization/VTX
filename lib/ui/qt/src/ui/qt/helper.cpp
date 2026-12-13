#include "ui/qt/helper.hpp"
#include "ui/qt/dialog/import_properties.hpp"
#include "ui/qt/dialog/trajectory_association.hpp"
#include "ui/qt/events.hpp"
#include <QAction>
#include <cassert>
#include <QPointer>
#include <QPushButton>
#include <QWidget>
#include <app/action/io.hpp>
#include <app/ecs.hpp>
#include <app/helper/script.hpp>
#include <app/helper/trajectory.hpp>
#include <app/services.hpp>
#include <exception>
#include <io/file_format.hpp>
#include <io/metadata.hpp>
#include <limits>
#include <type_traits>
#include <util/action_manager.hpp>
#include <util/event_hub.hpp>
#include <util/logger.hpp>
#include <variant>

namespace VTX::UI::QT::Helper
{
	namespace
	{
		template<typename T>
		std::optional<T> parseNumber( const QString & p_text, const QLocale & p_locale )
		{
			bool ok = false;
			T	 value {};
			if constexpr ( std::is_integral_v<T> )
			{
				value = p_locale.toLongLong( p_text, &ok );
			}
			else
			{
				value = p_locale.toDouble( p_text, &ok );
			}
			return ok ? std::optional<T>( value ) : std::nullopt;
		}
	} // namespace

	void centerWidget( QWidget & p_widget, const QRect & p_rect )
	{
		const int x = ( p_rect.width() - p_widget.width() ) / 2;
		const int y = ( p_rect.height() - p_widget.height() ) / 2;
		p_widget.move( x, y );
	}

	QColor toQColor( const Util::Color::Rgba & p_color )
	{
		// return QColor( p_color.x * 255, p_color.y * 255, p_color.z * 255, p_color.w * 255 );
		return QColor::fromRgbF( p_color.r(), p_color.g(), p_color.b(), p_color.a() );
	}

	void duplicateScript( const FilePath & p_path )
	{
		try
		{
			App::HUB().trigger<Events::ScriptCopied>( App::Helper::Script::duplicate( p_path ) );
		}
		catch ( const std::exception & p_e )
		{
			VTX_ERROR( "Unable to copy script {}: {}", p_path.string(), p_e.what() );
		}
	}

	void openFile( const FilePath & p_path )
	{
		if ( VTX::IO::isTrajectoryFileFormat( p_path ) && App::Helper::Trajectory::hasSystemAcceptingTrajectory() )
		{
			Dialog::TrajectoryAssociation dialog( p_path );
			dialog.exec();
		}
		else if ( VTX::IO::isDataFileFormat( p_path ) )
		{
			if ( App::REG().view<IO::Metadata>().empty() )
			{
				VTX_ERROR( "Unable to import properties from {}: no system loaded", p_path.string() );
				return;
			}

			try
			{
				Dialog::ImportProperties dialog( p_path );
				dialog.exec();
			}
			catch ( const std::exception & p_e )
			{
				VTX_ERROR( "Unable to import properties from {}: {}", p_path.string(), p_e.what() );
			}
		}
		else
		{
			App::ACTION().execute<App::Action::IO::Open>( p_path );
		}
	}

	QString moleculeLabel( const Core::Struct::Topology & p_topology, const Core::Struct::IndexRangeList & p_molecule )
	{
		const QString atomCount	   = formatNumber( p_molecule.count() );
		const Index	  firstResidue = p_topology.getAtomResidueIndex( p_molecule.getFirst() );
		const Index	  lastResidue  = p_topology.getAtomResidueIndex( p_molecule.getLast() - 1 ); // getLast() is exclusive.

		// Residue atoms are contiguous, so first and last atoms in the same residue => single residue.
		if ( firstResidue == lastResidue )
		{
			return QString( "Residue %1 (%2 atoms)" )
				.arg( QString::fromStdString( p_topology.getResidueName( firstResidue ) ) )
				.arg( atomCount );
		}

		const size_t category = toUnderlying( p_topology.getResidueCategory( firstResidue ) );
		assert( category < Core::ChemDB::Category::TYPE_STR.size() );
		const std::string_view categoryName = Core::ChemDB::Category::TYPE_STR[ category ];
		return QString( "%1 (%2 atoms)" )
			.arg( QString::fromUtf8( categoryName.data(), static_cast<qsizetype>( categoryName.size() ) ) )
			.arg( atomCount );
	}

	QString toQString( const Core::Struct::PropertyValue & p_value )
	{
		return std::visit(
			[]( const auto & p_typedValue ) -> QString
			{
				using Value = std::remove_cvref_t<decltype( p_typedValue )>;

				if constexpr ( std::is_same_v<Value, std::string> )
				{
					return QString::fromStdString( p_typedValue );
				}
				else if constexpr ( std::is_floating_point_v<Value> )
				{
					return formatNumber( p_typedValue, 'g', std::numeric_limits<Value>::digits10 );
				}
				else
				{
					return formatNumber( p_typedValue );
				}
			},
			p_value
		);
	}

	std::optional<Core::Struct::PropertyValue> toPropertyValue(
		const QString &					   p_text,
		const Core::Struct::PropertyValue & p_reference
	)
	{
		return std::visit(
			[ &p_text ]( const auto & p_typedValue ) -> std::optional<Core::Struct::PropertyValue>
			{
				using Value = std::remove_cvref_t<decltype( p_typedValue )>;

				if constexpr ( std::is_same_v<Value, std::string> )
				{
					return Core::Struct::PropertyValue( p_text.toStdString() );
				}
				else
				{
					std::optional<Value> value = parseNumber<Value>( p_text, QLocale() );
					if ( not value )
					{
						value = parseNumber<Value>( p_text, QLocale::c() );
					}
					return value ? std::optional<Core::Struct::PropertyValue>( *value ) : std::nullopt;
				}
			},
			p_reference
		);
	}

	QPushButton * makeActionButton( QAction & p_action, QWidget * const p_parent )
	{
		QPushButton * const button = makeQObject<QPushButton>( p_parent );
		const QPointer<QAction> action( &p_action );

		const auto sync = [ button, action ]()
		{
			if ( action.isNull() )
			{
				return;
			}

			button->setText( action->text() );
			button->setIcon( action->icon() );
			button->setToolTip( action->toolTip() );
			button->setEnabled( action->isEnabled() );
			button->setCheckable( action->isCheckable() );
			button->setChecked( action->isChecked() );
		};
		sync();

		QObject::connect( &p_action, &QAction::changed, button, sync );
		QObject::connect( button, &QPushButton::clicked, &p_action, &QAction::trigger );
		return button;
	}

	Util::Color::Rgba fromQColor( const QColor & p_color )
	{ return Util::Color::Rgba( p_color.redF(), p_color.greenF(), p_color.blueF(), p_color.alphaF() ); }

} // namespace VTX::UI::QT::Helper
