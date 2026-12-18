#include "ui/qt/dock_widget/options.hpp"
#include "ui/qt/action_registry.hpp"
#include "ui/qt/actions.hpp"
#include "ui/qt/events.hpp"
#include "ui/qt/helper.hpp"
#include "ui/qt/model/system_model.hpp"
#include "ui/qt/services.hpp"
#include "ui/qt/settings.hpp"
#include "ui/qt/style/icons.hpp"
#include "ui/qt/style/style_manager.hpp"
#include "ui/qt/widget/actionable_push_button.hpp"
#include "ui/qt/widget/renderer.hpp"
#include <QApplication>
#include <QDesktopServices>
#include <QFileDialog>
#include <QGroupBox>
#include <QProxyStyle>
#include <QPushButton>
#include <QStandardItemModel>
#include <QStyleFactory>
#include <app/action/accessibility.hpp>
#include <app/action/application.hpp>
#include <app/services.hpp>
#include <app/session.hpp>
#include <app/setting/accessibility.hpp>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <system_error>
#include <ui/qt/widget/sequence.hpp>
#include <util/action_manager.hpp>
#include <util/enum.hpp>
#include <util/event_hub.hpp>
#include <util/string.hpp>
#include <util/types.hpp>
#include <utility>

namespace
{
	constexpr QUtf8StringView TEXT_DISK_USAGE { "%1 : %2" };

	VTX::UI::QT::ActionRegistry::ActionParams _themeParams( const VTX::UI::QT::Style::E_THEME p_theme )
	{
		return VTX::UI::QT::ActionRegistry::ActionParams { { std::string( VTX::UI::QT::Action::Theme::PARAM_THEME ),
															 static_cast<int>( VTX::toUnderlying( p_theme ) ) } };
	}

	// To limit font combobox height.
	class ComboBoxListStyle : public QProxyStyle
	{
	  public:
		ComboBoxListStyle() : QProxyStyle( QStyleFactory::create( QApplication::style()->name() ) ) {}

		int styleHint(
			const StyleHint			 p_hint,
			const QStyleOption *	 p_option,
			const QWidget *			 p_widget,
			QStyleHintReturn * const p_returnData
		) const override
		{
			if ( p_hint == QStyle::SH_ComboBox_Popup )
			{
				return 0;
			}
			return QProxyStyle::styleHint( p_hint, p_option, p_widget, p_returnData );
		}
	};

} // namespace

namespace VTX::UI::QT::DockWidget
{

	Options::Options( QWidget * const p_parent ) : BaseDockWidget( p_parent, "Options" )
	{
		setAllowedAreas( Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea );
		setWindowIcon( STYLE().iconFromCodepoint( Style::Icons::OPTIONS ) );

		using namespace Widget;

		// Tree.
		auto * groupBoxTree = new QGroupBox( "System tree" );
		auto * layoutTree	= Helper::makeQObject<QVBoxLayout>( groupBoxTree );

		_comboBoxTreeViewMode = Helper::makeQObject<QComboBox>( this );
		_comboBoxTreeViewMode->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Preferred );
		_comboBoxTreeViewMode->setMinimumWidth( 0 );

		_comboBoxTreeViewMode->addItem( "By chain", toUnderlying( Model::SystemModel::ViewMode::ByChain ) );
		_comboBoxTreeViewMode->addItem( "By category", toUnderlying( Model::SystemModel::ViewMode::ByCategory ) );
		_comboBoxTreeViewMode->addItem( "By molecule", toUnderlying( Model::SystemModel::ViewMode::ByMolecule ) );

		const int treeViewMode
			= SETTINGS()
				  .value( SETTING_KEY_TREE_VIEW_MODE, toUnderlying( Model::SystemModel::ViewMode::ByChain ) )
				  .toInt();
		const int treeViewModeIndex = _comboBoxTreeViewMode->findData( treeViewMode );
		if ( treeViewModeIndex != -1 )
		{
			_comboBoxTreeViewMode->setCurrentIndex( treeViewModeIndex );
		}

		connect(
			_comboBoxTreeViewMode,
			&QComboBox::currentIndexChanged,
			[ this ]( const int )
			{
				const int viewMode = _comboBoxTreeViewMode->currentData().toInt();
				SETTINGS().setValue( SETTING_KEY_TREE_VIEW_MODE, viewMode );
				App::HUB().trigger<Events::TreeViewModeChanged>( viewMode );
			}
		);

		layoutTree->addWidget( _comboBoxTreeViewMode );

		// Sequence.
		auto * groupBoxSeq = new QGroupBox( "Sequence viewer" );
		auto * layoutSeq   = Helper::makeQObject<QVBoxLayout>( groupBoxSeq );

		_comboBoxSeqViewMode = Helper::makeQObject<QComboBox>( this );
		_comboBoxSeqViewMode->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Preferred );
		_comboBoxSeqViewMode->setMinimumWidth( 0 );

		_comboBoxSeqViewMode->addItem( "Author Residue IDs", toUnderlying( Model::SystemModel::ViewMode::ByChain ) );
		_comboBoxSeqViewMode->addItem( "Contiguous IDs", toUnderlying( Model::SystemModel::ViewMode::ByCategory ) );

		const int seqViewMode
			= SETTINGS()
				  .value( SETTING_KEY_SEQUENCE_VTX_RESID, toUnderlying( Widget::Sequence::Mode::OriginalResId ) )
				  .toInt();
		const int seqViewModeIndex = _comboBoxSeqViewMode->findData( seqViewMode );
		if ( seqViewModeIndex != -1 )
		{
			_comboBoxSeqViewMode->setCurrentIndex( seqViewModeIndex );
		}

		connect(
			_comboBoxSeqViewMode,
			&QComboBox::currentIndexChanged,
			[ this ]( const int )
			{
				const int viewMode = _comboBoxSeqViewMode->currentData().toInt();
				SETTINGS().setValue( SETTING_KEY_SEQUENCE_VTX_RESID, viewMode );
				App::HUB().trigger<Events::SequenceResIdChanged>( viewMode );
			}
		);

		layoutSeq->addWidget( _comboBoxSeqViewMode );

		// Display.
		// Theme.
		auto * groupBoxDisplay = new QGroupBox( "Display" );
		auto * layoutDisplay   = Helper::makeQObject<QVBoxLayout>( groupBoxDisplay );

		_comboBoxTheme = Helper::makeQObject<QComboBox>( this );
		_comboBoxTheme->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Preferred );
		_comboBoxTheme->setMinimumWidth( 0 );

		_comboBoxTheme->addItem( "System", static_cast<int>( toUnderlying( Style::E_THEME::SYSTEM ) ) );
		_comboBoxTheme->addItem( "Light", static_cast<int>( toUnderlying( Style::E_THEME::LIGHT ) ) );
		_comboBoxTheme->addItem( "Dark", static_cast<int>( toUnderlying( Style::E_THEME::DARK ) ) );
		_syncThemeComboBox();

		connect(
			_comboBoxTheme,
			&QComboBox::currentIndexChanged,
			[ this ]( const int )
			{
				const auto theme = static_cast<Style::E_THEME>( _comboBoxTheme->currentData().toInt() );
				UI_ACTIONS().trigger( Action::Theme::SET, _themeParams( theme ) );
			}
		);
		_themeChangedConnection = App::HUB().connect<Events::ThemeChanged, &Options::_onThemeChanged>( this );

		layoutDisplay->addWidget( _comboBoxTheme );

		// Font.
		_comboBoxFont = Helper::makeQObject<QComboBox>( this );
		_comboBoxFont->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Preferred );
		_comboBoxFont->setMinimumWidth( 0 );
		auto * const comboBoxFontStyle = new ComboBoxListStyle();
		comboBoxFontStyle->setParent( this );
		_comboBoxFont->setStyle( comboBoxFontStyle );
		_comboBoxFont->setMaxVisibleItems( 20 );

		auto * const fontModel = qobject_cast<QStandardItemModel *>( _comboBoxFont->model() );
		assert( fontModel != nullptr );

		const auto addFontHeader = [ this, fontModel ]( const QString & p_title )
		{
			_comboBoxFont->addItem( p_title );
			QStandardItem * const item = fontModel->item( _comboBoxFont->count() - 1 );
			QFont				  font = item->font();
			font.setBold( true );
			item->setFont( font );
			item->setEnabled( false );
		};

		const auto addFonts = [ this ]( const QStringList & p_fonts )
		{
			for ( const QString & fontName : p_fonts )
			{
				_comboBoxFont->addItem( fontName );
				_comboBoxFont->setItemData(
					_comboBoxFont->count() - 1, QFont( fontName, Style::DEFAULT_FONT_SIZE ), Qt::FontRole
				);
			}
		};

		addFontHeader( "Bundled" );
		addFonts( STYLE().getBundledFonts() );
		_comboBoxFont->insertSeparator( _comboBoxFont->count() );
		addFontHeader( "System" );
		addFonts( STYLE().getSystemFonts() );

		const QSignalBlocker blocker( _comboBoxFont );
		const auto &		 accessibility	   = App::ECS::getFirstComponent<App::Setting::Accessibility>();
		const bool			 forceDyslexicFont = accessibility.forceDyslexicFont;
		_comboBoxFont->setCurrentText(
			forceDyslexicFont ? SETTINGS().value( SETTING_KEY_FONT, Style::DEFAULT_FONT_FAMILY.toString() ).toString()
							  : STYLE().getCurrentFontFamily()
		);

		connect(
			_comboBoxFont,
			&QComboBox::currentTextChanged,
			[ this ]( const QString & p_fontName )
			{
				SETTINGS().setValue( SETTING_KEY_FONT, p_fontName );
				if ( not _checkBoxForceDyslexicFont->isChecked() )
				{
					STYLE().setFontFamily( p_fontName );
				}
			}
		);

		layoutDisplay->addWidget( _comboBoxFont );

		// Reset layout.
		auto * buttonResetLayout
			= Helper::makeQObject<ActionablePushButton>( UI_ACTIONS().getAction( Action::Theme::RESET_LAYOUT ), this );
		buttonResetLayout->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Preferred );
		buttonResetLayout->setMinimumWidth( 0 );
		layoutDisplay->addWidget( buttonResetLayout );

		// Accessibility.
		auto * groupBoxAccessibility = new QGroupBox( "Accessibility" );
		auto * layoutAccessibility	 = Helper::makeQObject<QVBoxLayout>( groupBoxAccessibility );

		layoutAccessibility->addWidget( Helper::makeQObject<QLabel>( "Color", this ) );

		_comboBoxColorAccessibilityMode = Helper::makeQObject<QComboBox>( this );
		_comboBoxColorAccessibilityMode->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Preferred );
		_comboBoxColorAccessibilityMode->setMinimumWidth( 0 );
		_comboBoxColorAccessibilityMode->addItem(
			"Default", toUnderlying( App::Setting::E_COLOR_ACCESSIBILITY_MODE::DEFAULT )
		);
		_comboBoxColorAccessibilityMode->addItem(
			"High contrast", toUnderlying( App::Setting::E_COLOR_ACCESSIBILITY_MODE::HIGH_CONTRAST )
		);
		_comboBoxColorAccessibilityMode->addItem(
			"Colorblind-friendly", toUnderlying( App::Setting::E_COLOR_ACCESSIBILITY_MODE::COLORBLIND )
		);

		const int colorModeIndex = _comboBoxColorAccessibilityMode->findData( toUnderlying( accessibility.colorMode ) );
		if ( colorModeIndex != -1 )
		{
			_comboBoxColorAccessibilityMode->setCurrentIndex( colorModeIndex );
		}

		connect(
			_comboBoxColorAccessibilityMode,
			&QComboBox::currentIndexChanged,
			[ this ]( const int )
			{
				const auto colorMode = static_cast<App::Setting::E_COLOR_ACCESSIBILITY_MODE>(
					_comboBoxColorAccessibilityMode->currentData().toUInt()
				);
				App::ACTION().execute<App::Action::Accessibility::SetColorMode>( colorMode );
			}
		);

		_checkBoxForceDyslexicFont = Helper::makeQObject<QCheckBox>( "Dyslexia-friendly font", this );
		_checkBoxForceDyslexicFont->setToolTip( "Use OpenDyslexic as the application font" );
		_checkBoxForceDyslexicFont->setWhatsThis( _checkBoxForceDyslexicFont->toolTip() );
		_checkBoxForceDyslexicFont->setChecked( forceDyslexicFont );
		_comboBoxFont->setEnabled( not forceDyslexicFont );

		connect(
			_checkBoxForceDyslexicFont,
			&QCheckBox::checkStateChanged,
			[ this ]( const int p_state )
			{
				const bool forceDyslexicFont = p_state == Qt::Checked;
				App::ACTION().execute<App::Action::Accessibility::SetForceDyslexicFont>( forceDyslexicFont );
				_comboBoxFont->setEnabled( not forceDyslexicFont );

				if ( forceDyslexicFont )
				{
					STYLE().setFontFamily( Style::DYSLEXIC_FONT_FAMILY );
				}
				else
				{
					STYLE().setFontFamily( _comboBoxFont->currentText() );
				}
			}
		);

		layoutAccessibility->addWidget( _comboBoxColorAccessibilityMode );
		layoutAccessibility->addWidget( _checkBoxForceDyslexicFont );

		// Inputs.
		auto * groupBoxInputs = new QGroupBox( "Inputs" );
		auto * layoutInputs	  = Helper::makeQObject<QVBoxLayout>( groupBoxInputs );
		_comboBoxKBLayout	  = Helper::makeQObject<QComboBox>( this );
		_comboBoxKBLayout->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Preferred );
		_comboBoxKBLayout->setMinimumWidth( 0 );

		const Widget::KB_LAYOUT defaultLayout
			= QLocale::system().language() == QLocale::French ? Widget::KB_LAYOUT::AZERTY : Widget::KB_LAYOUT::QWERTY;
		const Widget::KB_LAYOUT layout = static_cast<Widget::KB_LAYOUT>(
			SETTINGS().value( SETTING_KEY_KEYBOARD_LAYOUT, toUnderlying( defaultLayout ) ).toUInt()
		);

		for ( int l = 0; std::cmp_less( l, toUnderlying( Widget::KB_LAYOUT::COUNT ) ); l++ )
		{
			const Widget::KB_LAYOUT kbLayout   = static_cast<Widget::KB_LAYOUT>( l );
			const QString			layoutName = QString::fromUtf8( Util::Enum::enumName( kbLayout ) );
			_comboBoxKBLayout->addItem( layoutName, QVariant::fromValue( kbLayout ) );
		}

		connect(
			_comboBoxKBLayout,
			&QComboBox::currentIndexChanged,
			[]( int p_layout ) { App::HUB().trigger<Events::KeyboardLayoutChanged>( p_layout ); }
		);

		_comboBoxKBLayout->setCurrentIndex( toUnderlying( layout ) );

		layoutInputs->addWidget( _comboBoxKBLayout );

		// Graphics.
		auto * groupBoxGraphics = new QGroupBox( "Graphics" );
		auto * layoutGraphics	= Helper::makeQObject<QVBoxLayout>( groupBoxGraphics );
		_checkBoxVSync			= Helper::makeQObject<QCheckBox>( "Vertical synchronization", this );
		_checkBoxVSync->setToolTip( "Synchronize the frame rate with the screen refresh rate, applied on next start" );
		_checkBoxVSync->setWhatsThis(
			"Synchronize the frame rate with the screen refresh rate, applied on next start"
		);

		connect(
			_checkBoxVSync,
			&QCheckBox::checkStateChanged,
			[]( const int p_state )
			{ App::ACTION().execute<App::Action::Application::SetVSync>( p_state == Qt::Checked ); }
		);

		layoutGraphics->addWidget( _checkBoxVSync );

		_checkBoxSavePower = Helper::makeQObject<QCheckBox>( "Save GPU power", this );
		_checkBoxSavePower->setToolTip( "Render frame only on update" );
		_checkBoxSavePower->setWhatsThis( "Render frame only on update" );

		connect(
			_checkBoxSavePower,
			&QCheckBox::checkStateChanged,
			[]( const int p_state )
			{ App::ACTION().execute<App::Action::Application::SetSavePower>( p_state == Qt::Checked ); }
		);

		layoutGraphics->addWidget( _checkBoxSavePower );

		_checkBoxGPUTiming = Helper::makeQObject<QCheckBox>( "Log GPU time per pass", this );
		_checkBoxGPUTiming->setToolTip( "Log the average GPU time of each render pass" );
		_checkBoxGPUTiming->setWhatsThis( "Log the average GPU time of each render pass" );

		connect(
			_checkBoxGPUTiming,
			&QCheckBox::checkStateChanged,
			[]( const int p_state )
			{ App::ACTION().execute<App::Action::Application::SetGPUTiming>( p_state == Qt::Checked ); }
		);

		layoutGraphics->addWidget( _checkBoxGPUTiming );

		auto * groupBoxDiskUsage = _createDiskUsageGroupBox();

		_layout->addWidget( groupBoxTree );
		_layout->addWidget( groupBoxSeq );
		_layout->addWidget( groupBoxDisplay );
		_layout->addWidget( groupBoxAccessibility );
		_layout->addWidget( groupBoxInputs );
		_layout->addWidget( groupBoxGraphics );
		_layout->addWidget( groupBoxDiskUsage );
		_layout->addSpacerItem(
			std::make_unique<QSpacerItem>( 0, 0, QSizePolicy::Expanding, QSizePolicy::Expanding ).release()
		);

		_refreshFoldersInfos();

		// Settings.
		const QSignalBlocker b( _checkBoxVSync ); // Do not emit, opengl widget already knows.
		_checkBoxVSync->setChecked( SETTINGS().value( SETTING_KEY_VSYNC, Renderer::VSYNC_DEFAULT ).toBool() );
		const QSignalBlocker bSavePower( _checkBoxSavePower );
		_checkBoxSavePower->setChecked( SETTINGS().value( SETTING_KEY_SAVE_POWER, SAVE_POWER_DEFAULT ).toBool() );
		App::ACTION().execute<App::Action::Application::SetSavePower>( _checkBoxSavePower->isChecked() );

		connect(
			this,
			&QDockWidget::visibilityChanged,
			[ this ]( const bool p_visible )
			{
				if ( p_visible )
				{
					_refreshFoldersInfos();
				}
			}
		);

		connect(
			qApp,
			&QApplication::applicationStateChanged,
			this,
			[ this ]( const Qt::ApplicationState p_state )
			{
				if ( isVisible() && p_state == Qt::ApplicationActive )
				{
					_refreshFoldersInfos();
				}
			}
		);
	}

	Options::~Options()
	{
		SETTINGS().setValue( SETTING_KEY_TREE_VIEW_MODE, _comboBoxTreeViewMode->currentData().toInt() );
		SETTINGS().setValue( SETTING_KEY_KEYBOARD_LAYOUT, _comboBoxKBLayout->currentIndex() );
		SETTINGS().setValue( SETTING_KEY_VSYNC, _checkBoxVSync->isChecked() );
		SETTINGS().setValue( SETTING_KEY_SAVE_POWER, _checkBoxSavePower->isChecked() );
	}

	void Options::_syncThemeComboBox()
	{
		const int theme = toUnderlying( STYLE().getCurrentTheme() );
		const int index = _comboBoxTheme->findData( theme );
		if ( index != -1 )
		{
			const QSignalBlocker blocker( _comboBoxTheme );
			_comboBoxTheme->setCurrentIndex( index );
		}
	}

	void Options::_onThemeChanged( const Events::ThemeChanged & ) { _syncThemeComboBox(); }

	QGroupBox * Options::_createDiskUsageGroupBox()
	{
		auto * groupBox = new QGroupBox( "Disk usage" );
		auto * layout	= Helper::makeQObject<QVBoxLayout>( groupBox );

		_addDiskUsageRow( layout, "Data", App::SESSION().getCacheDir(), _labelCacheSize );
		_addDiskUsageRow( layout, "HDRIs", App::SESSION().getHdrisDir(), _labelHdriSize );
		_addDiskUsageRow( layout, "Snapshots", App::SESSION().getSnapshotsDir(), _labelSnapshotsSize );
		_addDiskUsageRow( layout, "Logs", App::SESSION().getLogsDir(), _labelLogsSize );

		return groupBox;
	}

	void Options::_addDiskUsageRow(
		QVBoxLayout *	   p_layout,
		const QString &	   p_title,
		const FilePath &   p_path,
		QPointer<QLabel> & p_labelSize
	)
	{
		auto * layoutRow  = Helper::makeChildLayout<QHBoxLayout>( *p_layout );
		auto * buttonOpen = Helper::makeQObject<QPushButton>( this );

		buttonOpen->setIcon( STYLE().iconFromCodepoint( Style::Icons::OPEN ) );
		buttonOpen->setToolTip( QString( "Open %1 folder" ).arg( p_title.toLower() ) );
		buttonOpen->setWhatsThis( buttonOpen->toolTip() );
		buttonOpen->setSizePolicy( QSizePolicy::Fixed, QSizePolicy::Preferred );
		buttonOpen->setMinimumWidth( 0 );

		connect(
			buttonOpen,
			&QPushButton::clicked,
			[ p_path ]() { QDesktopServices::openUrl( QUrl::fromLocalFile( QDir( p_path ).absolutePath() ) ); }
		);

		p_labelSize = Helper::makeQObject<QLabel>( this );
		p_labelSize->setSizePolicy( QSizePolicy::Ignored, QSizePolicy::Preferred );
		p_labelSize->setMinimumWidth( 0 );

		layoutRow->addWidget( p_labelSize );
		layoutRow->addWidget( buttonOpen );
	}

	void Options::_refreshFolderInfos(
		const FilePath & p_path,
		QLabel * const	 p_labelSize,
		const QString &	 p_title
	) const
	{
		size_t			size = 0;
		std::error_code error;
		for ( auto it_entry = std::filesystem::recursive_directory_iterator(
				  p_path, std::filesystem::directory_options::skip_permission_denied, error
			  );
			  not error && it_entry != std::filesystem::recursive_directory_iterator();
			  it_entry.increment( error ) )
		{
			std::error_code entryError;
			if ( not it_entry->is_regular_file( entryError ) )
			{
				continue;
			}

			const std::uintmax_t fileSize = it_entry->file_size( entryError );
			if ( not entryError )
			{
				size += fileSize;
			}
		}

		p_labelSize->setText(
			TEXT_DISK_USAGE.arg( p_title, QString::fromStdString( Util::String::memSizeToStr( size ) ) )
		);
	}

	void Options::_refreshFoldersInfos()
	{
		_refreshFolderInfos( App::SESSION().getCacheDir(), _labelCacheSize, "Data" );
		_refreshFolderInfos( App::SESSION().getHdrisDir(), _labelHdriSize, "HDRI" );
		_refreshFolderInfos( App::SESSION().getSnapshotsDir(), _labelSnapshotsSize, "Snapshots" );
		_refreshFolderInfos( App::SESSION().getLogsDir(), _labelLogsSize, "Logs" );
	}

} // namespace VTX::UI::QT::DockWidget
