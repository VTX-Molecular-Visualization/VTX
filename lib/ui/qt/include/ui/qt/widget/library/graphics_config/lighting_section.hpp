#pragma once

#include "ui/qt/widget/color_picker.hpp"
#include "ui/qt/widget/editable_slider.hpp"
#include "ui/qt/widget/library/graphics_config/section.hpp"
#include <QComboBox>
#include <QLabel>
#include <app/preset/graphics_config.hpp>

namespace VTX::UI::QT::Widget::Library::GraphicsConfig
{
	class LightingSection final : public Section
	{
	  public:
		explicit LightingSection( QWidget * );

		void setConfig( Entity, const App::Preset::GraphicsConfig & );

	  private:
		QPointer<QComboBox>		  _comboBoxShadingMode;
		QPointer<ColorPicker>	  _colorPickerLight;
		QPointer<QLabel>		  _labelLightIntensity;
		QPointer<EditableSlider>  _sliderLightIntensity;
		QPointer<QLabel>		  _labelAmbientIntensity;
		QPointer<EditableSlider>  _sliderAmbientIntensity;
		QPointer<QLabel>		  _labelToneMappingMode;
		QPointer<QComboBox>		  _comboBoxToneMappingMode;
		QPointer<QLabel>		  _labelToneMappingExposure;
		QPointer<EditableSlider>  _sliderToneMappingExposure;
		QPointer<QLabel>		  _labelSpecularFactor;
		QPointer<EditableSlider>  _sliderSpecularFactor;
		QPointer<QLabel>		  _labelShininess;
		QPointer<EditableSlider>  _sliderShininess;
		QPointer<QLabel>		  _labelToonSteps;
		QPointer<EditableSlider>  _sliderToonSteps;
	};
} // namespace VTX::UI::QT::Widget::Library::GraphicsConfig
