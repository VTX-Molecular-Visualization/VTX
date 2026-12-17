#pragma once

#include "base_preset_widget.hpp"
#include "ui/qt/widget/editable_slider.hpp"
#include "ui/qt/widget/hideable_goupe_box.hpp"
#include <QCheckBox>
#include <QLabel>
#include <app/action/representation.hpp>
#include <app/events.hpp>
#include <app/preset/representation.hpp>
#include <util/action_manager.hpp>
#include <util/event_hub.hpp>

namespace VTX::UI::QT::Widget::Library
{

	class Representation final : public BasePresetWidget<App::Preset::Representation>
	{
	  public:
		Representation( QWidget * p_parent );

	  protected:
		/**
		 * @brief Update the widget when the preset is updated from App.
		 */
		void _update( Entity ) override;

	  private:
		// Sphere.
		QPointer<HideableGroupBox> _groupboxSphere;
		QPointer<QComboBox>		   _comboBoxSphereRadiusType;
		QPointer<QLabel>		   _labelSphereRadiusAdd;
		QPointer<EditableSlider>   _sliderSphereRadiusAdd;
		QPointer<QLabel>		   _labelSphereRadiusFixed;
		QPointer<EditableSlider>   _sliderSphereRadiusFixed;
		QPointer<EditableSlider>   _sliderSphereOpacity;

		// Cylinder.
		QPointer<HideableGroupBox> _groupboxCylinder;
		QPointer<EditableSlider>   _sliderCylinderRadius;
		QPointer<QCheckBox>		   _checkBoxCylinderColorBlending;
		QPointer<EditableSlider>   _sliderCylinderOpacity;

		// Ribbon.
		QPointer<HideableGroupBox> _groupboxRibbon;
		QPointer<QCheckBox>		   _checkBoxRibbonColorBlending;
		QPointer<EditableSlider>   _sliderRibbonOpacity;

		// SES.
		QPointer<HideableGroupBox> _groupboxSes;
		QPointer<QComboBox>		   _comboBoxSesComputeMode;
		QPointer<QCheckBox>		   _checkBoxSesPolymer;
		QPointer<QCheckBox>		   _checkBoxSesCarbohydrate;
		QPointer<QCheckBox>		   _checkBoxSesLigand;
		QPointer<QCheckBox>		   _checkBoxSesOthers;
		QPointer<EditableSlider>   _sliderSesProbeRadius;
		QPointer<EditableSlider>   _sliderSesOpacity;

		VTX::Util::EventHub::ScopedConnection _rendererReadyConnection;

		template<VTX::Renderer::E_REPRESENTATION_VALUES S, typename T>
		void _changeValue( const T p_value )
		{ App::ACTION().execute<App::Action::Representation::Change<S, T>>( currentPreset(), p_value ); }

		void _applyLogic( const App::Preset::Representation & );
		void _refreshCUDAState();
		void _onRendererReady( const App::Events::RendererReady & );
		void _setSesCategoryEnabled( VTX::Renderer::E_SES_COMPUTE_MODE, bool );
		void _setSesMixedMode( bool );
	};

} // namespace VTX::UI::QT::Widget::Library
