#pragma once

#include "ui/qt/widget/editable_slider.hpp"
#include "ui/qt/widget/library/graphics_config/section.hpp"
#include <QComboBox>
#include <app/preset/graphics_config.hpp>

namespace VTX::UI::QT::Widget::Library::GraphicsConfig
{
	class SSAOSection final : public Section
	{
	  public:
		explicit SSAOSection( QWidget * );
		void setConfig( Entity, const App::Preset::GraphicsConfig & );

	  private:
		QPointer<QComboBox>		 _comboBoxMethod;
		QPointer<QComboBox>		 _comboBoxScale;
		QPointer<EditableSlider> _sliderIntensity;
		QPointer<EditableSlider> _sliderBlurSize;
	};
} // namespace VTX::UI::QT::Widget::Library::GraphicsConfig
