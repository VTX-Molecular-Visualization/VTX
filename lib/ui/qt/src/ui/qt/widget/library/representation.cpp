#include "ui/qt/widget/library/representation.hpp"
#include "ui/qt/helper.hpp"
#include <QLabel>

namespace VTX::UI::QT::Widget::Library
{

	Representation::Representation( QWidget * const p_parent ) :
		BasePresetWidget( p_parent ),
		_groupboxSphere( Helper::makeQObject<HideableGroupBox>( "Atoms", presetGroupBox() ) ),
		_comboBoxSphereRadiusType( Helper::makeQObject<QComboBox>( _groupboxSphere ) ),
		_labelSphereRadiusAdd( Helper::makeQObject<QLabel>( "Radius add", _groupboxSphere ) ),
		_sliderSphereRadiusAdd( Helper::makeQObject<EditableSlider>( Qt::Orientation::Horizontal, _groupboxSphere ) ),
		_labelSphereRadiusFixed( Helper::makeQObject<QLabel>( "Radius", _groupboxSphere ) ),
		_sliderSphereRadiusFixed( Helper::makeQObject<EditableSlider>( Qt::Orientation::Horizontal, _groupboxSphere ) ),
		_sliderSphereOpacity( Helper::makeQObject<EditableSlider>( Qt::Orientation::Horizontal, _groupboxSphere ) ),
		_groupboxCylinder( Helper::makeQObject<HideableGroupBox>( "Bonds", presetGroupBox() ) ),
		_sliderCylinderRadius( Helper::makeQObject<EditableSlider>( Qt::Orientation::Horizontal, _groupboxCylinder ) ),
		_checkBoxCylinderColorBlending( Helper::makeQObject<QCheckBox>( "Blend colors", _groupboxCylinder ) ),
		_sliderCylinderOpacity( Helper::makeQObject<EditableSlider>( Qt::Orientation::Horizontal, _groupboxCylinder ) ),
		_groupboxRibbon( Helper::makeQObject<HideableGroupBox>( "Ribbons", presetGroupBox() ) ),
		_checkBoxRibbonColorBlending( Helper::makeQObject<QCheckBox>( "Blend colors", _groupboxRibbon ) ),
		_sliderRibbonOpacity( Helper::makeQObject<EditableSlider>( Qt::Orientation::Horizontal, _groupboxRibbon ) ),
		_groupboxSes( Helper::makeQObject<HideableGroupBox>( "SES", presetGroupBox() ) ),
		_comboBoxSesComputeMode( Helper::makeQObject<QComboBox>( _groupboxSes ) ),
		_checkBoxSesPolymer( Helper::makeQObject<QCheckBox>( "Polymer", _groupboxSes ) ),
		_checkBoxSesCarbohydrate( Helper::makeQObject<QCheckBox>( "Carbohydrate", _groupboxSes ) ),
		_checkBoxSesLigand( Helper::makeQObject<QCheckBox>( "Ligand", _groupboxSes ) ),
		_checkBoxSesOthers( Helper::makeQObject<QCheckBox>( "Others", _groupboxSes ) ),
		_sliderSesProbeRadius( Helper::makeQObject<EditableSlider>( Qt::Orientation::Horizontal, _groupboxSes ) ),
		_sliderSesOpacity( Helper::makeQObject<EditableSlider>( Qt::Orientation::Horizontal, _groupboxSes ) )
	{
		using namespace Renderer;

		setTitle( "Edit representation" );

		// Sphere.
		addWidget( _groupboxSphere );

		_groupboxSphere->addWidget( _comboBoxSphereRadiusType );
		_comboBoxSphereRadiusType->addItem( "Van der Waals radius" );
		_comboBoxSphereRadiusType->addItem( "Fixed radius" );

		_groupboxSphere->addWidget( _labelSphereRadiusAdd );
		_groupboxSphere->addWidget( _sliderSphereRadiusAdd );
		_sliderSphereRadiusAdd->setMinimum( RADIUS_SPHERE_ADD_MIN );
		_sliderSphereRadiusAdd->setMaximum( RADIUS_SPHERE_ADD_MAX );
		_sliderSphereRadiusAdd->setSuffix( QStringLiteral( u"\u00C5" ) );

		_groupboxSphere->addWidget( _labelSphereRadiusFixed );
		_groupboxSphere->addWidget( _sliderSphereRadiusFixed );
		_sliderSphereRadiusFixed->setMinimum( RADIUS_SPHERE_FIXED_MIN );
		_sliderSphereRadiusFixed->setMaximum( RADIUS_SPHERE_FIXED_MAX );
		_sliderSphereRadiusFixed->setSuffix( QStringLiteral( u"\u00C5" ) );

		_groupboxSphere->addWidget( Helper::makeQObject<QLabel>( "Opacity", _groupboxSphere ) );
		_groupboxSphere->addWidget( _sliderSphereOpacity );
		_sliderSphereOpacity->setMinimum( OPACITY_MIN );
		_sliderSphereOpacity->setMaximum( OPACITY_MAX );

		// Cylinder.
		addWidget( _groupboxCylinder );

		_groupboxCylinder->addWidget( Helper::makeQObject<QLabel>( "Radius", _groupboxCylinder ) );
		_groupboxCylinder->addWidget( _sliderCylinderRadius );
		_sliderCylinderRadius->setMinimum( RADIUS_CYLINDER_MIN );
		_sliderCylinderRadius->setMaximum( RADIUS_CYLINDER_MAX );
		_sliderCylinderRadius->setSuffix( QStringLiteral( u"\u00C5" ) );

		_groupboxCylinder->addWidget( _checkBoxCylinderColorBlending );

		_groupboxCylinder->addWidget( Helper::makeQObject<QLabel>( "Opacity", _groupboxCylinder ) );
		_groupboxCylinder->addWidget( _sliderCylinderOpacity );
		_sliderCylinderOpacity->setMinimum( OPACITY_MIN );
		_sliderCylinderOpacity->setMaximum( OPACITY_MAX );

		// Ribbon.
		addWidget( _groupboxRibbon );

		_groupboxRibbon->addWidget( _checkBoxRibbonColorBlending );

		_groupboxRibbon->addWidget( Helper::makeQObject<QLabel>( "Opacity", _groupboxRibbon ) );
		_groupboxRibbon->addWidget( _sliderRibbonOpacity );
		_sliderRibbonOpacity->setMinimum( OPACITY_MIN );
		_sliderRibbonOpacity->setMaximum( OPACITY_MAX );

		// SES.
		addWidget( _groupboxSes );

		_groupboxSes->addWidget( Helper::makeQObject<QLabel>( "Surface mode", _groupboxSes ) );
		_groupboxSes->addWidget( _comboBoxSesComputeMode );
		_comboBoxSesComputeMode->addItem( "Separate surfaces" );
		_comboBoxSesComputeMode->addItem( "Single surface" );

		_groupboxSes->addWidget( Helper::makeQObject<QLabel>( "Categories", _groupboxSes ) );
		_groupboxSes->addWidget( _checkBoxSesPolymer );
		_groupboxSes->addWidget( _checkBoxSesCarbohydrate );
		_groupboxSes->addWidget( _checkBoxSesLigand );
		_groupboxSes->addWidget( _checkBoxSesOthers );

		_groupboxSes->addWidget( Helper::makeQObject<QLabel>( "Probe radius", _groupboxSes ) );
		_groupboxSes->addWidget( _sliderSesProbeRadius );
		_sliderSesProbeRadius->setMinimum( SES_PROBE_RADIUS_MIN );
		_sliderSesProbeRadius->setMaximum( SES_PROBE_RADIUS_MAX );
		_sliderSesProbeRadius->setSuffix( QStringLiteral( u"\u00C5" ) );

		_groupboxSes->addWidget( Helper::makeQObject<QLabel>( "Opacity", _groupboxSes ) );
		_groupboxSes->addWidget( _sliderSesOpacity );
		_sliderSesOpacity->setMinimum( OPACITY_MIN );
		_sliderSesOpacity->setMaximum( OPACITY_MAX );

		// Connect widget callbacks.
		connect(
			_groupboxSphere,
			&HideableGroupBox::toggled,
			[ this ]( const bool p_checked ) { _changeValue<E_REPRESENTATION_VALUES::HAS_SPHERE, bool>( p_checked ); }
		);

		connect(
			_comboBoxSphereRadiusType,
			QOverload<int>::of( &QComboBox::currentIndexChanged ),
			[ this ]( const int p_index )
			{ _changeValue<E_REPRESENTATION_VALUES::IS_SPHERE_RADIUS_FIXED, bool>( static_cast<bool>( p_index ) ); }
		);

		connect(
			_sliderSphereRadiusAdd,
			&EditableSlider::valueChanged,
			[ this ]( const float p_value )
			{ _changeValue<E_REPRESENTATION_VALUES::RADIUS_SPHERE_ADD, float>( p_value ); }
		);

		connect(
			_sliderSphereRadiusFixed,
			&EditableSlider::valueChanged,
			[ this ]( const float p_value )
			{ _changeValue<E_REPRESENTATION_VALUES::RADIUS_SPHERE_FIXED, float>( p_value ); }
		);

		connect(
			_sliderSphereOpacity,
			&EditableSlider::valueChanged,
			[ this ]( const float p_value ) { _changeValue<E_REPRESENTATION_VALUES::SPHERE_OPACITY, float>( p_value ); }
		);

		connect(
			_groupboxCylinder,
			&HideableGroupBox::toggled,
			[ this ]( const bool p_checked ) { _changeValue<E_REPRESENTATION_VALUES::HAS_CYLINDER, bool>( p_checked ); }
		);

		connect(
			_sliderCylinderRadius,
			&EditableSlider::valueChanged,
			[ this ]( const float p_value )
			{ _changeValue<E_REPRESENTATION_VALUES::RADIUS_CYLINDER, float>( p_value ); }
		);

		connect(
			_checkBoxCylinderColorBlending,
			&QCheckBox::toggled,
			[ this ]( const bool p_checked )
			{ _changeValue<E_REPRESENTATION_VALUES::CYLINDER_COLOR_BLENDING, bool>( p_checked ); }
		);

		connect(
			_sliderCylinderOpacity,
			&EditableSlider::valueChanged,
			[ this ]( const float p_value )
			{ _changeValue<E_REPRESENTATION_VALUES::CYLINDER_OPACITY, float>( p_value ); }
		);

		connect(
			_groupboxRibbon,
			&HideableGroupBox::toggled,
			[ this ]( const bool p_checked ) { _changeValue<E_REPRESENTATION_VALUES::HAS_RIBBON, bool>( p_checked ); }
		);

		connect(
			_checkBoxRibbonColorBlending,
			&QCheckBox::toggled,
			[ this ]( const bool p_checked )
			{ _changeValue<E_REPRESENTATION_VALUES::RIBBON_COLOR_BLENDING, bool>( p_checked ); }
		);

		connect(
			_sliderRibbonOpacity,
			&EditableSlider::valueChanged,
			[ this ]( const float p_value ) { _changeValue<E_REPRESENTATION_VALUES::RIBBON_OPACITY, float>( p_value ); }
		);

		connect(
			_groupboxSes,
			&HideableGroupBox::toggled,
			[ this ]( const bool p_checked ) { _changeValue<E_REPRESENTATION_VALUES::HAS_SES, bool>( p_checked ); }
		);

		connect(
			_comboBoxSesComputeMode,
			QOverload<int>::of( &QComboBox::currentIndexChanged ),
			[ this ]( const int p_index ) { _setSesMixedMode( p_index == 1 ); }
		);

		connect(
			_checkBoxSesPolymer,
			&QCheckBox::toggled,
			[ this ]( const bool p_checked ) { _setSesCategoryEnabled( E_SES_COMPUTE_MODE::POLYMER, p_checked ); }
		);

		connect(
			_checkBoxSesCarbohydrate,
			&QCheckBox::toggled,
			[ this ]( const bool p_checked ) { _setSesCategoryEnabled( E_SES_COMPUTE_MODE::CARBOHYDRATE, p_checked ); }
		);

		connect(
			_checkBoxSesLigand,
			&QCheckBox::toggled,
			[ this ]( const bool p_checked ) { _setSesCategoryEnabled( E_SES_COMPUTE_MODE::LIGAND, p_checked ); }
		);

		connect(
			_checkBoxSesOthers,
			&QCheckBox::toggled,
			[ this ]( const bool p_checked ) { _setSesCategoryEnabled( E_SES_COMPUTE_MODE::OTHERS, p_checked ); }
		);

		connect(
			_sliderSesProbeRadius,
			&EditableSlider::valueChanged,
			[ this ]( const float p_value )
			{ _changeValue<E_REPRESENTATION_VALUES::SES_PROBE_RADIUS, float>( p_value ); }
		);

		connect(
			_sliderSesOpacity,
			&EditableSlider::valueChanged,
			[ this ]( const float p_value ) { _changeValue<E_REPRESENTATION_VALUES::SES_OPACITY, float>( p_value ); }
		);

		// Enable SES if available.
		_refreshCUDAState();
		_rendererReadyConnection
			= App::HUB().connect<App::Events::RendererReady, &Representation::_onRendererReady>( this );
	}

	void Representation::_onRendererReady( const App::Events::RendererReady & ) { _refreshCUDAState(); }

	void Representation::_refreshCUDAState()
	{
		const bool cudaAvailable = App::RENDERER().getInfos().cudaAvailable;
		_groupboxSes->setEnabled( cudaAvailable );
		if ( not cudaAvailable )
		{
			_groupboxSes->setTitle( "SES (CUDA not available)" );
		}
		else
		{
			_groupboxSes->setTitle( "SES" );
		}
	}

	void Representation::_update( Entity p_e )
	{
		auto & preset = App::REG().get<App::Preset::Representation>( p_e );

		const QSignalBlocker blocker0( _groupboxSphere );
		const QSignalBlocker blocker1( _comboBoxSphereRadiusType );
		const QSignalBlocker blocker2( _sliderSphereRadiusAdd );
		const QSignalBlocker blocker3( _sliderSphereRadiusFixed );
		const QSignalBlocker blocker4( _groupboxCylinder );
		const QSignalBlocker blocker5( _sliderCylinderRadius );
		const QSignalBlocker blocker6( _checkBoxCylinderColorBlending );
		const QSignalBlocker blocker7( _groupboxRibbon );
		const QSignalBlocker blocker8( _checkBoxRibbonColorBlending );
		const QSignalBlocker blocker9( _groupboxSes );
		const QSignalBlocker blocker10( _comboBoxSesComputeMode );
		const QSignalBlocker blocker11( _checkBoxSesPolymer );
		const QSignalBlocker blocker12( _checkBoxSesCarbohydrate );
		const QSignalBlocker blocker13( _checkBoxSesLigand );
		const QSignalBlocker blocker14( _checkBoxSesOthers );
		const QSignalBlocker blocker15( _sliderSesProbeRadius );
		const QSignalBlocker blocker16( _sliderSphereOpacity );
		const QSignalBlocker blocker17( _sliderCylinderOpacity );
		const QSignalBlocker blocker18( _sliderRibbonOpacity );
		const QSignalBlocker blocker19( _sliderSesOpacity );

		_groupboxSphere->setChecked( preset.hasSphere );
		_comboBoxSphereRadiusType->setCurrentIndex( preset.isRadiusSphereFixed ? 1 : 0 );
		_sliderSphereRadiusAdd->setValue( preset.radiusSphereAdd );
		_sliderSphereRadiusFixed->setValue( preset.radiusSphereFixed );
		_sliderSphereOpacity->setValue( preset.sphereOpacity );
		_groupboxCylinder->setChecked( preset.hasCylinder );
		_sliderCylinderRadius->setValue( preset.radiusCylinder );
		_checkBoxCylinderColorBlending->setChecked( preset.cylinderColorBlending );
		_sliderCylinderOpacity->setValue( preset.cylinderOpacity );
		_groupboxRibbon->setChecked( preset.hasRibbon );
		_checkBoxRibbonColorBlending->setChecked( preset.ribbonColorBlending );
		_sliderRibbonOpacity->setValue( preset.ribbonOpacity );
		_groupboxSes->setChecked( preset.hasSes );
		_comboBoxSesComputeMode->setCurrentIndex(
			Util::Enum::hasAnyBit( preset.sesComputeMode, Renderer::E_SES_COMPUTE_MODE::MIXED ) ? 1 : 0
		);
		_checkBoxSesPolymer->setChecked(
			Util::Enum::hasAnyBit( preset.sesComputeMode, Renderer::E_SES_COMPUTE_MODE::POLYMER )
		);
		_checkBoxSesCarbohydrate->setChecked(
			Util::Enum::hasAnyBit( preset.sesComputeMode, Renderer::E_SES_COMPUTE_MODE::CARBOHYDRATE )
		);
		_checkBoxSesLigand->setChecked(
			Util::Enum::hasAnyBit( preset.sesComputeMode, Renderer::E_SES_COMPUTE_MODE::LIGAND )
		);
		_checkBoxSesOthers->setChecked(
			Util::Enum::hasAnyBit( preset.sesComputeMode, Renderer::E_SES_COMPUTE_MODE::OTHERS )
		);
		_sliderSesProbeRadius->setValue( preset.sesProbeRadius );
		_sliderSesOpacity->setValue( preset.sesOpacity );

		_applyLogic( preset );
	}

	void Representation::_applyLogic( const App::Preset::Representation & p_preset )
	{
		// Sphere.
		const bool isFixed = p_preset.isRadiusSphereFixed;
		_labelSphereRadiusAdd->setVisible( not isFixed );
		_sliderSphereRadiusAdd->setVisible( not isFixed );
		_labelSphereRadiusFixed->setVisible( isFixed );
		_sliderSphereRadiusFixed->setVisible( isFixed );
	}

	void Representation::_setSesCategoryEnabled( const Renderer::E_SES_COMPUTE_MODE p_category, const bool p_enabled )
	{
		Renderer::E_SES_COMPUTE_MODE mode
			= App::REG().get<App::Preset::Representation>( currentPreset() ).sesComputeMode;

		if ( p_enabled )
		{
			mode = mode | p_category;
		}
		else
		{
			mode = mode & ~p_category;
		}

		_changeValue<Renderer::E_REPRESENTATION_VALUES::SES_COMPUTE_MODE, Renderer::E_SES_COMPUTE_MODE>( mode );
	}

	void Representation::_setSesMixedMode( const bool p_enabled )
	{
		Renderer::E_SES_COMPUTE_MODE mode
			= App::REG().get<App::Preset::Representation>( currentPreset() ).sesComputeMode;

		if ( p_enabled )
		{
			mode = mode | Renderer::E_SES_COMPUTE_MODE::MIXED;
		}
		else
		{
			mode = mode & ~Renderer::E_SES_COMPUTE_MODE::MIXED;
		}

		_changeValue<Renderer::E_REPRESENTATION_VALUES::SES_COMPUTE_MODE, Renderer::E_SES_COMPUTE_MODE>( mode );
	}

} // namespace VTX::UI::QT::Widget::Library
