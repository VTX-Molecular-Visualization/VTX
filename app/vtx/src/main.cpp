#include <app/arguments.hpp>
#include <app/session.hpp>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>
#include <tuple>
#include <util/logger.hpp>

// Conditional includes.
#if VTX_UI_QT
#include <ui/qt/application.hpp>
#else
#include <app/vtx_app.hpp>
#endif

#if VTX_TOOL_EXAMPLE
#include <tool/example/example_tool.hpp>
#endif

#if VTX_TOOL_MDPREP
#include <tool/mdprep/mdprep.hpp>
#endif

#if VTX_TOOL_TOPOLOGY_EDITOR
#include <tool/topology_editor/topology_editor.hpp>
#endif

#if VTX_TOOL_STRUCTALIGN
#include <tool/structalign/structalign.hpp>
#endif

#ifdef _WIN32
#include <windows.h>
// Force high performance GPU on Windows.
extern "C"
{
	__declspec( dllexport ) uint32_t NvOptimusEnablement				  = 0x00000001;
	__declspec( dllexport ) int		 AmdPowerXpressRequestHighPerformance = 1;
}
#endif

#ifdef __linux__
#include <filesystem>
#endif

namespace
{
	[[noreturn]] void onTerminate() noexcept
	{
		const auto report = []( const char * const p_reason ) noexcept
		{
			std::ignore = std::fputs( "Fatal error: std::terminate called (", stderr );
			std::ignore = std::fputs( p_reason, stderr );
			std::ignore = std::fputs( ")\n", stderr );
			std::ignore = std::fflush( stderr );
			if ( VTX::Util::Logger::isInitialized() )
			{
				VTX::VTX_CRITICAL( "Fatal error: std::terminate called ({})", p_reason );
			}
		};

		try
		{
			if ( const std::exception_ptr error = std::current_exception() )
			{
				std::rethrow_exception( error );
			}
			report( "no active exception" );
		}
		catch ( const std::exception & p_e )
		{
			report( p_e.what() );
		}
		catch ( ... )
		{
			report( "unknown exception" );
		}

		if ( VTX::Util::Logger::isInitialized() )
		{
			try
			{
				VTX::Util::Logger::stop();
			}
			catch ( ... )
			{
				std::ignore = std::fputs( "Failed to stop logger\n", stderr );
			}
		}
		std::abort();
	}

#ifdef __linux__
	// Force high performance GPU on Linux.
	void requestDedicatedGpu() noexcept
	{
		std::error_code error;
		if ( not std::filesystem::exists( "/proc/driver/nvidia/version", error ) )
		{
			return;
		}
		// NOLINTBEGIN(concurrency-mt-unsafe)
		setenv( "__NV_PRIME_RENDER_OFFLOAD", "1", 0 );
		setenv( "__GLX_VENDOR_LIBRARY_NAME", "nvidia", 0 );
		// NOLINTEND(concurrency-mt-unsafe)
	}
#endif

#ifdef _WIN32
	void redirectStdStreams() noexcept
	{
		FILE * stream = nullptr;
		std::ignore	  = freopen_s( &stream, "CONOUT$", "w", stdout );
		std::ignore	  = freopen_s( &stream, "CONOUT$", "w", stderr );
		std::ignore	  = freopen_s( &stream, "CONIN$", "r", stdin );
	}

	/**
	 * @brief On windows, the console returns before the text is returned. The behavior is tight to the Windows OS : a

	 * * console starts a new process and returns, then the process writes stuff in the console. It makes the help text
	 * appear
	 * after where the user expect the cursor to be, making it look like it is stuck even though it is not. To
	 * work around this, we add an "enter" input after we flush the stdcout to have a fresh cursor after the help text.
	 All
	 * this stuff is pointless on linux as the console waits for the process to finish before returning hand.
	 */
	void unblockParentConsole()
	{
		std::cout.flush();
		// Inject Enter to unblock the cmd.exe prompt that fired before our output.
		INPUT_RECORD ir = {};
		// INPUT_RECORD is a Win32 union.
		// NOLINTBEGIN(cppcoreguidelines-pro-type-union-access)
		ir.EventType						= KEY_EVENT;
		ir.Event.KeyEvent.bKeyDown			= TRUE;
		ir.Event.KeyEvent.wRepeatCount		= 1;
		ir.Event.KeyEvent.wVirtualKeyCode	= VK_RETURN;
		ir.Event.KeyEvent.wVirtualScanCode	= MapVirtualKey( VK_RETURN, MAPVK_VK_TO_VSC );
		ir.Event.KeyEvent.uChar.UnicodeChar = L'\r';
		// NOLINTEND(cppcoreguidelines-pro-type-union-access)

		DWORD written {};
		WriteConsoleInput( GetStdHandle( STD_INPUT_HANDLE ), &ir, 1, &written );
	}
#endif
} // namespace

int main( int p_argc, char * p_argv[] )
{
	using namespace VTX;

	std::set_terminate( &onTerminate );

#ifdef __linux__
	requestDedicatedGpu();
#endif

#ifdef _WIN32
#pragma comment( linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup" )
	// Attach to parent console if launched from CLI (cmd/PowerShell).
	// Falls through silently if launched from Explorer (no parent console).
	const bool hasParentConsole = AttachConsole( ATTACH_PARENT_PROCESS );
	if ( hasParentConsole )
	{
		redirectStdStreams();
	}
#endif

	try
	{
		App::Session::handleStartupActivation();

		App::Arguments			   argss;
		std::optional<std::string> help;
		{
			App::ArgumentParser parser( p_argc, p_argv );
			parser.parse();
			if ( parser.needHelp() )
			{
				help = parser.help();
			}
			parser.get( argss );
		}

#ifdef _DEBUG
		argss.debug = true;
#endif

#ifdef _WIN32
		if ( not hasParentConsole && argss.debug )
		{
			AllocConsole();
			redirectStdStreams();
		}
#endif

		if ( help )
		{
			std::cout << '\n' << *help;
#ifdef _WIN32
			if ( hasParentConsole )
			{
				unblockParentConsole();
			}
#endif
			return EXIT_SUCCESS;
		}

#if VTX_UI_QT
		if ( not argss.noGui )
		{
			// To set before QApplication construction.
			QCoreApplication::setAttribute( Qt::AA_CompressHighFrequencyEvents );

			Q_INIT_RESOURCE( vtx_qt_resources_ui );
			UI::QT::Application app( p_argc, p_argv, std::move( argss ) );
#if VTX_TOOL_EXAMPLE
			Q_INIT_RESOURCE( vtx_qt_resources_tool_example );
			app.addTool<Tool::Example::ExampleTool>();
#endif
#if VTX_TOOL_MDPREP
			Q_INIT_RESOURCE( vtx_qt_resources_tool_mdprep );
			app.addTool<Tool::Mdprep::MdPrep>();
#endif
#if VTX_TOOL_TOPOLOGY_EDITOR
			app.addTool<Tool::TopologyEditor::TopologyEditor>();
#endif

#if VTX_TOOL_STRUCTALIGN
			app.addTool<Tool::Structalign::StructAlign>();
#endif

			return app.start();
		}
#endif

		App::VTXApp app( std::move( argss ) );
#if VTX_TOOL_EXAMPLE
		app.addTool<Tool::Example::ExampleTool>();
#endif
#if VTX_TOOL_MDPREP
		app.addTool<Tool::Mdprep::MdPrep>();
#endif
#if VTX_TOOL_TOPOLOGY_EDITOR
		app.addTool<Tool::TopologyEditor::TopologyEditor>();
#endif
		app.start();

		return EXIT_SUCCESS;
	}
	catch ( const std::exception & p_e )
	{
		std::ignore = std::fputs( "Unhandled exception: ", stderr );
		std::ignore = std::fputs( p_e.what(), stderr );
		std::ignore = std::fputs( "\n", stderr );
		return EXIT_FAILURE;
	}
	catch ( ... )
	{
		std::ignore = std::fputs( "Unhandled unknown exception\n", stderr );
		return EXIT_FAILURE;
	}
}
