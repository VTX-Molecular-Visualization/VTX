#include "ui/qt/application.hpp"
#include "ui/qt/action_registry.hpp"
#include "ui/qt/resources.hpp"
#include "ui/qt/selection_manager.hpp"
#include "ui/qt/services.hpp"
#include "ui/qt/style/style_manager.hpp"
#include "ui/qt/widget/main_window.hpp"
#include "ui/qt/widget/opengl_renderer.hpp"
#include "ui/qt/widget/renderer.hpp"
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QSurfaceFormat>
#include <app/constants.hpp>
#include <app/ecs.hpp>
#include <app/services.hpp>
#include <app/session.hpp>
#include <cstdlib>
#include <memory>
#include <renderer/renderer.hpp>
#include <ui/qt/actions.hpp>
#include <util/event_hub.hpp>
#include <util/logger.hpp>

namespace VTX::UI::QT
{

	Application::Application( int & p_argc, char ** p_argv, App::Arguments && p_args ) :
		QApplication( p_argc, p_argv ), _app( std::move( p_args ) )
	{
		using namespace Resources;
		using namespace App;

		QSurfaceFormat::setDefaultFormat( Widget::OpenGLRenderer::surfaceFormat( Widget::Renderer::VSYNC_DEFAULT ) );

		_splashScreen = std::make_unique<QSplashScreen>( QPixmap( QString::fromUtf8( Resources::SPRITE_SPLASH ) ) );
		_splashScreen->show();

		// Application info.
		const std::string version	  = std::to_string( VERSION_MAJOR ) + "." + std::to_string( VERSION_MINOR ) + "."
										+ std::to_string( VERSION_PATCH );
		std::string		  displayName = APPLICATION_DISPLAY_NAME.data() + std::string( " " ) + version + "-beta";
		if ( ARGS().debug )
		{
			displayName += " (Debug)";
		}

		setWindowIcon( QIcon( QPixmap( QString::fromUtf8( SPRITE_LOGO ) ) ) );
		setApplicationDisplayName( QString::fromStdString( displayName ) );
		setApplicationName( QString::fromUtf8( APPLICATION_NAME ) );
		setApplicationVersion( QString::fromStdString( version ) );
		setOrganizationName( QString::fromUtf8( ORGANIZATION_NAME ) );
		setOrganizationDomain( QString::fromUtf8( ORGANIZATION_DOMAIN ) );

		// Connect quit.
		connect(
			this,
			&QCoreApplication::aboutToQuit,
			[]() noexcept
			{
				VTX_TRACE( "QCoreApplication::aboutToQuit" );
				try
				{
					// Properly destroy graphics resources before Qt kill native surfaces.
					if ( App::ECS::hasCtx<Widget::MainWindow>() )
					{
						if ( Widget::OpenGLRenderer * const openGLRenderer = MAIN_WINDOW().getOpenGLRenderer() )
						{
							openGLRenderer->makeCurrent();
						}
					}
					App::RENDERER().clear();
				}
				catch ( const std::exception & p_e )
				{
					VTX_ERROR( "Exception during renderer cleanup: {}", p_e.what() );
				}
				catch ( ... )
				{
					VTX_ERROR( "Unknown exception during renderer cleanup" );
				}
			}
		);

		// Connect the main loop.
		_timer.setSingleShot( true );
		_timer.setTimerType( Qt::PreciseTimer );
		connect( &_timer, &QTimer::timeout, [ this ]() noexcept { _app.update(); } );
	}

	Application::~Application()
	{
		// Delete elements that need SETTING().
		try
		{
			App::ECS::removeCtx<Widget::MainWindow>();
			App::ECS::removeCtx<ActionRegistry>();
			App::ECS::removeCtx<Style::StyleManager>();
		}
		catch ( const std::exception & p_e )
		{
			VTX_ERROR( "Exception during UI cleanup: {}", p_e.what() );
		}
		catch ( ... )
		{
			VTX_ERROR( "Unknown exception during UI cleanup" );
		}

		// Save settings on disk.
		try
		{
			SETTINGS().save();
		}
		catch ( const std::exception & e )
		{
			VTX_ERROR( "Failed to save settings: {}", e.what() );
		}
		catch ( ... )
		{
			VTX_ERROR( "Failed to save settings: unknown exception" );
		}
	}

	int Application::start()
	{
		QTimer::singleShot( 0, this, &Application::_postQtStartup );

		// Run Qt main loop.
		const int exitCode = exec();
		VTX_TRACE( "Application::start(): Qt loop exited" );
		_timer.stop();
		return exitCode;
	}

	void Application::stop()
	{
		VTX_TRACE( "Application::stop()" );
		// Safely quit Qt main loop.
		QTimer::singleShot( 0, this, &QCoreApplication::quit );
	}

	bool Application::notify( QObject * const p_receiver, QEvent * const p_event ) noexcept
	{
		try
		{
			return QApplication::notify( p_receiver, p_event );
		}
		catch ( const std::exception & p_e )
		{
			VTX_ERROR( "{}", p_e.what() );
			return true;
		}
		catch ( ... )
		{
			VTX_ERROR( "Unknown exception in Qt event handler" );
			return true;
		}
	}

	void Application::_postQtStartup()
	{
		try
		{
			_app.startServices();

			try
			{
				App::ECS::setCtx<Settings>();
			}
			catch ( const std::exception & p_e )
			{
				VTX_ERROR( "Failed to restore settings: {}", p_e.what() );
			}

			QSurfaceFormat::setDefaultFormat(
				Widget::OpenGLRenderer::surfaceFormat( Widget::OpenGLRenderer::isVSyncEnabled() )
			);

			App::ECS::setCtx<Style::StyleManager>();
			App::ECS::setCtx<ActionRegistry>();
			App::ECS::setCtx<SelectionManager>( this );

			Action::registerActions( UI_ACTIONS() );
			for ( auto & tool : _app.getTools() )
			{
				assert( tool != nullptr );
				tool->registerActions();
			}

			App::ECS::setCtx<Widget::MainWindow>();

			UI_ACTIONS().installShortcuts( MAIN_WINDOW() );

			for ( auto & tool : _app.getTools() )
			{
				assert( tool != nullptr );
				tool->buildUI();
			}

			MAIN_WINDOW().restoreLayout();

			_applicationStopConnection = App::HUB().connect<App::Events::ApplicationStop, &Application::stop>( this );
			_app.createInitialEntities();

			// Show the native window before creating the OpenGL context.
			MAIN_WINDOW().show();
			QCoreApplication::processEvents();

			if ( App::ARGS().noGraphics )
			{
				VTX_WARNING( "No graphics backend initialization" );
			}
			else if ( not _setQtOpenGL() )
			{
				if ( Widget::OpenGLRenderer * const openGLRenderer = MAIN_WINDOW().getOpenGLRenderer() )
				{
					openGLRenderer->deleteLater();
				}
				App::HUB().trigger<App::Events::ApplicationError>(
					"Unable to create OpenGL context. Update your drivers and check your hardware "
					"compatibility."
				);
			}
			_app.finishStartup();
			_app.handleArgs();

			_splashScreen->finish( &MAIN_WINDOW() );

			_app.setFrameScheduler( &Application::_onWake, this );
		}
		catch ( const std::exception & p_e )
		{
			VTX_ERROR( "Startup failed: {}", p_e.what() );
			QCoreApplication::exit( EXIT_FAILURE );
		}
		catch ( ... )
		{
			VTX_ERROR( "Unknown exception during startup" );
			QCoreApplication::exit( EXIT_FAILURE );
		}
	}

	bool Application::_setQtOpenGL()
	{
		Widget::OpenGLRenderer * const openGLRenderer = MAIN_WINDOW().getOpenGLRenderer();
		if ( openGLRenderer == nullptr || not openGLRenderer->createGLContext() )
		{
			return false;
		}

		Widget::OpenGLRenderer & glRenderer = *openGLRenderer;

		Renderer::Context::OpenGLSurface surface;
		surface.getProcAddress
			= [ &glRenderer ]( const char * const p_name ) { return glRenderer.getGLProcAddress( p_name ); };
		surface.swapBuffers		   = [ &glRenderer ]() { glRenderer.swapGLBuffers(); };
		surface.defaultFramebuffer = glRenderer.getGLDefaultFramebuffer();
		surface.setSwapInterval	   = [ &glRenderer ]( const int p_interval )
		{
			if ( not glRenderer.setGLSwapInterval( p_interval ) )
			{
				VTX_WARNING( "[Qt] Swap interval {} is not supported", p_interval );
			}
		};

		try
		{
			App::RENDERER().setBackend(
				Renderer::Context::ExternalContextInfo { surface }, App::SESSION().getApplicationDir()
			);
			return true;
		}
		catch ( const std::exception & p_e )
		{
			VTX_ERROR( "{}", p_e.what() );
			glRenderer.destroyGLContext();
			return false;
		}
	}

	void Application::_scheduleFrame()
	{
		if ( not _timer.isActive() )
		{
			_timer.start( 0 );
		}
	}

	void Application::_onWake( void * const p_application ) noexcept
	{
		try
		{
			QMetaObject::invokeMethod(
				static_cast<Application *>( p_application ), &Application::_scheduleFrame, Qt::QueuedConnection
			);
		}
		catch ( ... )
		{
			LOGGER::logException( "Failed to schedule frame" );
		}
	}
} // namespace VTX::UI::QT
