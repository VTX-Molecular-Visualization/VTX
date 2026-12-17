#include "app/python_binding/color.hpp"
#include "app/system/color.hpp"
#include <pybind11/pybind11.h>
#include <python_binding/binding/helper.hpp>

namespace VTX::App::PythonBinding
{
	void ColorBinder::bind( Module & p_vtxModule )
	{
		const pybind11::module_ & module = p_vtxModule.pyModule();

		VTX::PythonBinding::Helper::declareEnum<App::System::E_COLOR_SCHEME>( module, "COLOR_SCHEME", "Color scheme." );
		VTX::PythonBinding::Helper::declareEnum<App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE>(
			module, "SECONDARY_STRUCTURE_COLOR_SCHEME", "Secondary structure color scheme."
		);
		VTX::PythonBinding::Helper::declareEnum<Util::Color::E_GRADIENT>( module, "GRADIENT", "Color gradient." );
		VTX::PythonBinding::Helper::declareEnum<App::System::E_GRADIENT_SCALE>(
			module, "GRADIENT_SCALE", "Scale applied to property values before mapping them on a gradient."
		);
	}
} // namespace VTX::App::PythonBinding
