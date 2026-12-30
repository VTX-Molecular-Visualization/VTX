#pragma once

#include <util/math/range_list.hpp>
#include <util/types.hpp>

namespace VTX::Core::Struct
{
	using IndexRangeList = Util::Math::RangeList<Index>;

	/**
	 * @brief Hold sets of atoms of a system bonded to one another.
	 */
	struct Molecules
	{
		bool noBonds
			= true; // Water can be represented by a single oxygen. Plus there is ions. So if an atom is not found in
					// the molecules but noBonds is false, it means that it is a legitimate lonely atom.
		std::vector<IndexRangeList> molecules; // Store indexes of atoms belonging to the same molecule.
	};
} // namespace VTX::Core::Struct