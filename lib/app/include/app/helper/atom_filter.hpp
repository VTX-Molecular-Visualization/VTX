#pragma once

#include <io/writer/system.hpp>

namespace VTX::App::System
{
	struct Visibility;
	struct Selection;
} // namespace VTX::App::System

/**
 * @brief Collections of classes to be used as atomFilters.
 * Initially intended to be used for writing.
 */
namespace VTX::App::Helper::AtomFilter
{
	VTX::IO::Writer::AtomFilter visible( const App::System::Visibility & );
	VTX::IO::Writer::AtomFilter selected( const App::System::Selection & );
} // namespace VTX::App::Helper::AtomFilter
