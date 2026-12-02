#include "ui/qt/style/style_manager.hpp"
#include "ui/qt/resources.hpp"
#include "ui/qt/services.hpp"
#include <QIcon>
#include <app/ecs.hpp>
#include <app/setting/accessibility.hpp>
#include <util/enum.hpp>
#include <util/logger.hpp>

namespace
{
	using namespace VTX::UI::QT::Style;

	QPalette _makeLightPalette()
	{
		QPalette p;

		p.setColor( QPalette::Window, QColor( 240, 240, 240 ) );
		p.setColor( QPalette::WindowText, Qt::black );
		p.setColor( QPalette::Base, Qt::white );
		p.setColor( QPalette::AlternateBase, QColor( 225, 225, 225 ) );
		p.setColor( QPalette::ToolTipBase, Qt::white );
		p.setColor( QPalette::ToolTipText, Qt::black );
		p.setColor( QPalette::Text, Qt::black );
		p.setColor( QPalette::Button, QColor( 240, 240, 240 ) );
		p.setColor( QPalette::ButtonText, Qt::black );
		p.setColor( QPalette::BrightText, Qt::red );

		p.setColor( QPalette::Highlight, QColor( 76, 163, 224 ) );
		p.setColor( QPalette::HighlightedText, Qt::white );

		p.setColor( QPalette::Disabled, QPalette::Text, QColor( 150, 150, 150 ) );
		p.setColor( QPalette::Disabled, QPalette::ButtonText, QColor( 150, 150, 150 ) );

		return p;
	}

	QPalette _makeDarkPalette()
	{
		QPalette p;

		p.setColor( QPalette::Window, QColor( 53, 53, 53 ) );
		p.setColor( QPalette::WindowText, Qt::white );
		p.setColor( QPalette::Base, QColor( 42, 42, 42 ) );
		p.setColor( QPalette::AlternateBase, QColor( 66, 66, 66 ) );
		p.setColor( QPalette::ToolTipBase, Qt::white );
		p.setColor( QPalette::ToolTipText, Qt::white );
		p.setColor( QPalette::Text, Qt::white );
		p.setColor( QPalette::Button, QColor( 53, 53, 53 ) );
		p.setColor( QPalette::ButtonText, Qt::white );
		p.setColor( QPalette::BrightText, Qt::red );

		p.setColor( QPalette::Highlight, QColor( 100, 100, 100 ) );
		p.setColor( QPalette::HighlightedText, Qt::white );

		p.setColor( QPalette::Disabled, QPalette::Text, QColor( 127, 127, 127 ) );
		p.setColor( QPalette::Disabled, QPalette::ButtonText, QColor( 127, 127, 127 ) );

		return p;
	}
} // namespace

namespace VTX::UI::QT::Style
{

	StyleManager::StyleManager()
	{
		using namespace Resources;

		// Set Desktop style.
		// ("windows11", "windowsvista", "Windows", "Fusion")
		Q_APP()->setStyle( "Fusion" );

		QFontDatabase::addApplicationFont( QString::fromUtf8( FONT_MATERIAL_SYMBOLS ) );

		for ( const QUtf8StringView font : { FONT_CASCADIA_CODE, FONT_LIBERATION_MONO, FONT_INTER, FONT_OPEN_DYSLEXIC } )
		{
			const int id = QFontDatabase::addApplicationFont( QString::fromUtf8( font ) );
			for ( const QString & family : QFontDatabase::applicationFontFamilies( id ) )
			{
				if ( not _bundledFonts.contains( family ) )
				{
					_bundledFonts.append( family );
				}
			}
		}

		// Linux only?
		// QIcon::setThemeName( "Material Symbols Outlined" );

		// Save system palette.
		_themePalettes[ toUnderlying( E_THEME::SYSTEM ) ] = Q_APP()->palette();
		_themePalettes[ toUnderlying( E_THEME::LIGHT ) ]  = _makeLightPalette();
		_themePalettes[ toUnderlying( E_THEME::DARK ) ]	  = _makeDarkPalette();

		// Load theme from settings.
		bool restored = false;
		try
		{
			const QString themeName = SETTINGS().value( SETTING_KEY_THEME, "" ).toString();
			const E_THEME theme
				= themeName.isEmpty() ? DEFAULT_THEME : Util::Enum::enumCast<E_THEME>( themeName.toStdString() );
			const bool forceDyslexicFont = App::ECS::getFirstComponent<App::Setting::Accessibility>().forceDyslexicFont;
			if ( forceDyslexicFont )
			{
				setFontFamily( DYSLEXIC_FONT_FAMILY );
			}
			else
			{
				setFontFamily( SETTINGS().value( SETTING_KEY_FONT, DEFAULT_FONT_FAMILY.toString() ).toString() );
			}
			setTheme( theme );
			restored = true;
		}
		catch ( const std::exception & p_e )
		{
			VTX_ERROR( "Failed to restore style from settings: {}", p_e.what() );
		}
		catch ( ... )
		{
			VTX_ERROR( "Failed to restore style from settings: unknown exception" );
		}
		if ( not restored )
		{
			setFontFamily( DEFAULT_FONT_FAMILY );
			setTheme( DEFAULT_THEME );
		}
	}

	StyleManager::~StyleManager()
	{
		try
		{
			const QString themeName = QString::fromUtf8( Util::Enum::enumName( _currentTheme ) );
			SETTINGS().setValue( SETTING_KEY_THEME, themeName );
			if ( not App::ECS::getFirstComponent<App::Setting::Accessibility>().forceDyslexicFont )
			{
				SETTINGS().setValue( SETTING_KEY_FONT, getCurrentFontFamily() );
			}
		}
		catch ( const std::exception & p_e )
		{
			VTX_ERROR( "Failed to save style to settings: {}", p_e.what() );
		}
		catch ( ... )
		{
			VTX_ERROR( "Failed to save style to settings: unknown exception" );
		}
	}

	void StyleManager::setTheme( const E_THEME p_theme )
	{
		auto & pal = _themePalettes[ toUnderlying( p_theme ) ];

		// Ensure inactive highlight color is the same as active.
		pal.setColor( QPalette::Inactive, QPalette::Highlight, pal.color( QPalette::Active, QPalette::Highlight ) );

		Q_APP()->setPalette( pal );
		_currentTheme = p_theme;
	}

	void StyleManager::setFontFamily( const QAnyStringView p_fontName )
	{
		QFont appFont( p_fontName.toString(), DEFAULT_FONT_SIZE );
		appFont.setStyleHint( QFont::Monospace );
		Q_APP()->setFont( appFont );
	}

	QColor StyleManager::getErrorColor() const { return _isDarkTheme() ? QColor( Qt::red ) : QColor( 200, 0, 0 ); }

	QColor StyleManager::getWarningColor() const
	{ return _isDarkTheme() ? QColor( Qt::yellow ) : QColor( 176, 96, 0 ); }

	QColor StyleManager::getDebugColor() const { return _isDarkTheme() ? QColor( Qt::darkCyan ) : QColor( 0, 110, 110 ); }

	QColor StyleManager::getPythonInputColor() const
	{ return _isDarkTheme() ? QColor( Qt::green ) : QColor( 0, 140, 0 ); }

	QColor StyleManager::getPythonOutputColor() const
	{ return _isDarkTheme() ? QColor( Qt::darkGreen ) : QColor( 0, 100, 0 ); }

	bool StyleManager::_isDarkTheme() const
	{ return _themePalettes[ toUnderlying( _currentTheme ) ].color( QPalette::Window ).lightness() < 128; }

	QIcon StyleManager::iconFromCodepoint( const Codepoint p_codepoint )
	{ return QIcon( new CodepointIconEngine( p_codepoint ) ); }

	QStringList StyleManager::getSystemFonts() const
	{
		QStringList fonts;

		const QString iconsFamily = DEFAULT_FONT_FAMILY_ICONS.toString();

		// Filter not useful.
		for ( const QString & family : QFontDatabase::families() )
		{
			if ( _bundledFonts.contains( family ) || family == iconsFamily )
			{
				continue;
			}

			if ( QFontDatabase::isPrivateFamily( family ) || not QFontDatabase::isScalable( family ) )
			{
				continue;
			}

			const QList<QFontDatabase::WritingSystem> writingSystems = QFontDatabase::writingSystems( family );
			if ( not writingSystems.contains( QFontDatabase::Latin )
				 || writingSystems.contains( QFontDatabase::Symbol ) )
			{
				continue;
			}

			fonts.append( family );
		}

		return fonts;
	}

} // namespace VTX::UI::QT::Style
