#pragma once

#include <util/math/range_list.hpp>

namespace VTX::Core::Struct
{

	/**
	 * @brief Hold sets of atoms of a system bonded to one another.
	 */
	struct Molecules
	{
		bool noBonds
			= true; // Water can be represented by a single oxygen. Plus there is ions. So if an atom is not found in
					// the molecules but noBonds is false, it means that it is a legitimate lonely atom.
		std::list<Util::Math::RangeList<Index>> molecules; // Store indexes of atoms belonging to the same molecule.
	};
} // namespace VTX::Core::Struct