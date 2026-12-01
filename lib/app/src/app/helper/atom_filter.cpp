#include "app/system/selection.hpp"
#include "app/system/visibility.hpp"
//
#include "app/helper/atom_filter.hpp"

namespace VTX::App::Helper::AtomFilter
{
	VTX::IO::Writer::AtomFilter visible( const App::System::Visibility & p_visibility )
	{
		return [ &p_visibility ]( const size_t & p_atomIdx ) { return p_visibility.atoms.test( p_atomIdx ); };
	}

	VTX::IO::Writer::AtomFilter selected( const App::System::Selection & p_selection )
	{
		return [ &p_selection ]( const size_t & p_atomIdx ) { return p_selection.atoms.test( p_atomIdx ); };
	}
} // namespace VTX::App::Helper::AtomFilter
