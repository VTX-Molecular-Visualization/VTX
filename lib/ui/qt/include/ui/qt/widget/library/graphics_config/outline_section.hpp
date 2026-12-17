#pragma once

#include "ui/qt/widget/color_picker.hpp"
#include "ui/qt/widget/editable_slider.hpp"
#include "ui/qt/widget/library/graphics_config/section.hpp"
#include <app/preset/graphics_config.hpp>

namespace VTX::UI::QT::Widget::Library::GraphicsConfig
{
	class OutlineSection final : public Section
	{
	  public:
		explicit OutlineSection( QWidget * );
		void setConfig( Entity, const App::Preset::GraphicsConfig & );

	  private:
		QPointer<ColorPicker>	 _colorPicker;
		QPointer<EditableSlider> _sliderSensitivity;
		QPointer<EditableSlider> _sliderThickness;
	};
} // namespace VTX::UI::QT::Widget::Library::GraphicsConfig
