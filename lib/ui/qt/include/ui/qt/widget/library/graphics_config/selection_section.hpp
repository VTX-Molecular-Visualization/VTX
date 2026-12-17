#pragma once

#include "ui/qt/widget/color_picker.hpp"
#include "ui/qt/widget/library/graphics_config/section.hpp"
#include <app/preset/graphics_config.hpp>

namespace VTX::UI::QT::Widget::Library::GraphicsConfig
{
	class SelectionSection final : public Section
	{
	  public:
		explicit SelectionSection( QWidget * );
		void setConfig( Entity, const App::Preset::GraphicsConfig & );

	  private:
		QPointer<ColorPicker> _colorPicker;
	};
} // namespace VTX::UI::QT::Widget::Library::GraphicsConfig
