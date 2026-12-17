#pragma once

#include "ui/qt/widget/editable_slider.hpp"
#include "ui/qt/widget/library/graphics_config/section.hpp"
#include <app/preset/graphics_config.hpp>

namespace VTX::UI::QT::Widget::Library::GraphicsConfig
{
	class CRTSection final : public Section
	{
	  public:
		explicit CRTSection( QWidget * );
		void setConfig( Entity, const App::Preset::GraphicsConfig & );

	  private:
		QPointer<EditableSlider> _sliderCurvatureX;
		QPointer<EditableSlider> _sliderCurvatureY;
		QPointer<EditableSlider> _sliderRatio;
		QPointer<EditableSlider> _sliderGraninessX;
		QPointer<EditableSlider> _sliderGraninessY;
		QPointer<EditableSlider> _sliderVignetteRoundness;
		QPointer<EditableSlider> _sliderVignetteIntensity;
		QPointer<EditableSlider> _sliderBrightness;
	};
} // namespace VTX::UI::QT::Widget::Library::GraphicsConfig
