#pragma once

#include "ui/qt/widget/editable_slider.hpp"
#include "ui/qt/widget/library/graphics_config/section.hpp"
#include <QCheckBox>
#include <app/preset/graphics_config.hpp>

namespace VTX::UI::QT::Widget::Library::GraphicsConfig
{
	class PixelizeSection final : public Section
	{
	  public:
		explicit PixelizeSection( QWidget * );
		void setConfig( Entity, const App::Preset::GraphicsConfig & );

	  private:
		QPointer<EditableSlider> _sliderSize;
		QPointer<QCheckBox>		 _checkBoxBackground;
	};
} // namespace VTX::UI::QT::Widget::Library::GraphicsConfig
