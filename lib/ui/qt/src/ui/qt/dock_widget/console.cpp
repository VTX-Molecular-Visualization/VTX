#include "ui/qt/dock_widget/console.hpp"
#include "ui/qt/helper.hpp"
#include "ui/qt/services.hpp"
#include "ui/qt/style/style_manager.hpp"
#include <QApplication>
#include <QDesktopServices>
#include <QRegularExpression>
#include <QToolBar>
#include <QUrl>
#include <app/constants.hpp>
#include <app/services.hpp>
#include <filesystem>
#include <string>
#include <system_error>

namespace VTX::UI::QT::DockWidget
{
	namespace
	{
		// Get color from log level/hint.
		QColor _getLogColor( const VTX::Util::LogInfo & p_logInfo, const QColor & p_defaultColor )
		{
			if ( p_logInfo.hint == VTX::Util::LOG_HINT::STD )
			{
				if ( p_logInfo.level == ::VTX::Util::LOG_LEVEL::LOG_ERROR )
				{
					return STYLE().getErrorColor();
				}
				if ( p_logInfo.level == ::VTX::Util::LOG_LEVEL::LOG_WARNING )
				{
					return STYLE().getWarningColor();
				}
				if ( p_logInfo.level == ::VTX::Util::LOG_LEVEL::LOG_DEBUG )
				{
					return STYLE().getDebugColor();
				}
			}
			else if ( p_logInfo.hint == VTX::Util::LOG_HINT::PY_IN )
			{
				return STYLE().getPythonInputColor();
			}
			else if ( p_logInfo.hint == VTX::Util::LOG_HINT::PY_OUT )
			{
				return STYLE().getPythonOutputColor();
			}

			return p_defaultColor;
		}

		// Print log and insert links.
		void _insertLogText( QTextCursor & p_cursor, const QString & p_text, const QTextCharFormat & p_format )
		{
			static const QRegularExpression linkRegex( QString::fromUtf8( VTX::App::LOG_LINK_REGEX ) );

			qsizetype						current = 0;
			QRegularExpressionMatchIterator matches = linkRegex.globalMatch( p_text );

			while ( matches.hasNext() )
			{
				const QRegularExpressionMatch match = matches.next();
				const QString				  label = match.captured( 1 );
				const QUrl					  url	= QUrl::fromLocalFile( label );

				p_cursor.insertText( p_text.sliced( current, match.capturedStart() - current ), p_format );

				QTextCharFormat linkFormat = p_format;
				linkFormat.setAnchor( true );
				linkFormat.setAnchorHref( url.toString() );
				linkFormat.setFontUnderline( true );
				p_cursor.insertText( label, linkFormat );

				current = match.capturedEnd();
			}

			p_cursor.insertText( p_text.sliced( current ), p_format );
		}

		// Open link.
		void _openConsoleLink( const QUrl & p_url )
		{
			if ( not p_url.isLocalFile() )
			{
				return;
			}

			const FilePath path = p_url.toLocalFile().toStdString();

			std::error_code error;
			const FilePath	target = std::filesystem::is_directory( path, error ) ? path : path.parent_path();
			if ( target.empty() )
			{
				return;
			}

			QDesktopServices::openUrl( QUrl::fromLocalFile( QString::fromStdString( target.string() ) ) );
		}

		// Purge.
		void _purgeOldLogs( QTextDocument & p_document )
		{
			if ( p_document.blockCount() <= static_cast<int>( CONSOLE_LOG_COUNT ) )
			{
				return;
			}

			QTextCursor removeCursor( &p_document );
			removeCursor.movePosition( QTextCursor::Start );
			removeCursor.movePosition( QTextCursor::EndOfBlock, QTextCursor::KeepAnchor );
			removeCursor.movePosition( QTextCursor::NextCharacter, QTextCursor::KeepAnchor );
			removeCursor.removeSelectedText();
		}
	} // namespace

	Console::Console( QWidget * const p_parent ) :
		BaseDockWidget( p_parent, "Console" ), _textEdit( Helper::makeQObject<QTextBrowser>( _root ) )
	{
		setAllowedAreas( Qt::BottomDockWidgetArea | Qt::TopDockWidgetArea );

		// Log area.
		QFont font( Style::DEFAULT_FONT_FAMILY_SEQUENCE.toString(), Style::DEFAULT_FONT_SIZE );
		font.setStyleHint( QFont::Monospace );
		_textEdit->setFont( font );
		_textEdit->setReadOnly( true );
		_textEdit->setWordWrapMode( QTextOption::WrapAnywhere );
		_textEdit->setVerticalScrollBarPolicy( Qt::ScrollBarPolicy::ScrollBarAsNeeded );
		_textEdit->setContextMenuPolicy( Qt::ContextMenuPolicy::CustomContextMenu );
		_textEdit->setOpenLinks( false );
		_textEdit->setOpenExternalLinks( false );

		connect(
			_textEdit, &QTextBrowser::anchorClicked, this, []( const QUrl & p_url ) { _openConsoleLink( p_url ); } );

		// Context menu.
		connect( _textEdit,
				 &QTextBrowser::customContextMenuRequested,
				 this,
				 [ & ]( const QPoint & p_pos )
				 {
					 QMenu			 menu( this );
					 QAction * const clearAction = Helper::makeQObject<QAction>( "Clear", &menu );
					 connect( clearAction, &QAction::triggered, this, &Console::clear );
					 menu.addAction( clearAction );
					 menu.exec( _textEdit->mapToGlobal( p_pos ) );
				 } );

		// Get logs and push to main thread.
		_logConnection = App::HUB().connect<Util::LogInfo, &Console::log>( this );

		// Command launcher.
		_commandLauncher = Helper::makeQObject<UI::QT::Widget::CommandLauncher>( this );

		_layout->addWidget( _textEdit );
		_layout->addWidget( _commandLauncher );
	}

	void Console::log( const VTX::Util::LogInfo & p_logInfo )
	{
		if ( p_logInfo.message == "\n" )
		{
			return;
		}
		const std::string message = fmt::format( "[{}] {}", p_logInfo.date, p_logInfo.message );
		const QColor	  color	  = _getLogColor( p_logInfo, _textEdit->palette().text().color() );

		QTextCharFormat format;
		format.setForeground( color );

		QTextCursor cursor = _textEdit->textCursor();
		cursor.movePosition( QTextCursor::End );
		if ( not _textEdit->document()->isEmpty() )
		{
			cursor.insertBlock();
		}
		cursor.setCharFormat( format );
		_insertLogText( cursor, QString::fromStdString( message ), format );

		_purgeOldLogs( *_textEdit->document() );

		_textEdit->moveCursor( QTextCursor::End );
		_textEdit->ensureCursorVisible();
	}

	void Console::clear() { _textEdit->clear(); }

} // namespace VTX::UI::QT::DockWidget
