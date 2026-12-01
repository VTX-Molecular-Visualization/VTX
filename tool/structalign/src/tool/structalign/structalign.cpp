#include <tool/structalign/shared.hpp>
#include <tool/structalign/structalign.hpp>
#include <tool/structalign/ui/qt/screen_form.hpp>
#include <ui/qt/action_registry.hpp>
#include <ui/qt/dock_widget/base_dock_widget.hpp>
#include <ui/qt/services.hpp>
#include <ui/qt/widget/main_window.hpp>

namespace VTX::Tool::Structalign
{
	constexpr std::string_view ACTION_OPEN_STRUCTALIGN = "tool.structalign.open";

	namespace
	{
		App::UI::DescAction openStructAlignAction()
		{
			App::UI::DescAction action;
			action.key		= ACTION_OPEN_STRUCTALIGN;
			action.name		= "StructAlign";
			action.tip		= "Align molecular systems";
			action.icon		= "sprite/structural_alignment_icon.png";
			action.shortcut = "ctrl+alt+A";
			return action;
		}

		// Class responsible for managing the mdprep main window by coordinating the common form and the md engine
		// specifics.
		class MainWindow : public UI::QT::DockWidget::BaseDockWidget<MainWindow>
		{
		  public:
			inline static const QSize PREFERRED_SIZE { 500, 720 };

		  private:
			StructureAlignmentParameters						   _paramaeters;
			std::optional<VTX::Tool::Structalign::ui::ScreenForms> _screen;

		  public:
			MainWindow( QWidget * const p_parent ) : BaseDockWidget( p_parent, "Structure Alignment" )
			{
				this->setWindowIcon( QIcon( ":/sprite/structural_alignment_icon.png" ) );

				QWidget * screenWidget = VTX::UI::QT::Helper::makeQObject<QWidget>( _layout->parentWidget() );
				_layout->addWidget( screenWidget );

				setWindowState( Qt::WindowState::WindowActive );
				resize( PREFERRED_SIZE );
				_screen.emplace( screenWidget, _paramaeters );
			}
		};

		void openStructAlign()
		{
			static QPointer<MainWindow> win;
			bool						justCreated = false;
			if ( win.isNull() )
			{
				auto & mainWindow = UI::QT::MAIN_WINDOW();
				win				  = mainWindow.createDockWidget<MainWindow>( Qt::RightDockWidgetArea );
				justCreated		  = true;
			}

			if ( win->isHidden() or justCreated ) // A justCreated window is not hidden but we need to size it and show
			// it properly
			{
				win->resize( win->PREFERRED_SIZE );
				win->show();
				QTimer::singleShot(
					0, win.data(), [ win = win ] { win->raise(); }
				); // The widget is not raised consistently on the same loop
			}
			else
			{
				win->hide();
			}
		}

	} // namespace

	StructAlign::StructAlign() = default;

	void StructAlign::registerActions()
	{
		UI::QT::UI_ACTIONS().registerAction(
			openStructAlignAction(), []( const UI::QT::ActionRegistry::ActionContext & ) { openStructAlign(); }
		);
	}

	void StructAlign::buildUI()
	{
		auto & mainWindow = UI::QT::MAIN_WINDOW();
		mainWindow.addMenuAction( "Tool", ACTION_OPEN_STRUCTALIGN );
		mainWindow.addToolBarAction( "Tool", ACTION_OPEN_STRUCTALIGN );
	}
} // namespace VTX::Tool::Structalign
