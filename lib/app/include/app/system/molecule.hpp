#pragma once

#include <core/struct/molecule.hpp>
#include <core/struct/topology.hpp>

namespace VTX::App::System
{

	void parseMolecules( const Core::Struct::Topology &, Core::Struct::Molecules & );
} // namespace VTX::App::System