#pragma once

#include "renderer/color.hpp"
#include "renderer/source/key.hpp"
#include <core/struct/topology.hpp>
#include <cstdint>
#include <functional>
#include <span>
#include <util/enum.hpp>
#include <util/math/bitset.hpp>
#include <util/math/range.hpp>
#include <util/types.hpp>
#include <util/uid.hpp>

namespace VTX::Renderer::Source
{
	/**
	 * @brief System dirty flags.
	 */
	enum struct E_SYSTEM_DIRTY : uint8_t
	{
		VTX_ENUM_ENABLE_BITMASK,
		NONE		   = 0,
		STRUCTURE	   = 1 << 0,
		TRANSFORM	   = 1 << 1,
		TRAJECTORY	   = 1 << 2,
		COLOR		   = 1 << 3,
		REPRESENTATION = 1 << 4,
		VISIBILITY	   = 1 << 5,
		SELECTION	   = 1 << 6,
		ALL			   = STRUCTURE | TRANSFORM | TRAJECTORY | COLOR | REPRESENTATION | VISIBILITY | SELECTION
	};

	/**
	 * @brief System interface for data access.
	 */
	class System
	{
	  public:
		/**
		 * @brief Visitors.
		 */
		using PositionVisitor		= std::function<void( std::span<const Vec3f> )>;
		using RepresentationVisitor = std::function<void( Key, const Core::Struct::IndexRangeList & )>;

		virtual ~System() = default;

		/**
		 * @brief Get data associated with the given key.
		 */
		virtual const Core::Struct::Topology & topology( Key ) const	= 0;
		virtual Util::Math::Range<UID32>	   atomUids( Key ) const	= 0;
		virtual Util::Math::Range<UID32>	   residueUids( Key ) const = 0;
		virtual const Util::Math::BitSet &	   visibility( Key ) const	= 0;
		virtual const Util::Math::BitSet &	   selection( Key ) const	= 0;

		/**
		 * @brief Visit system to retrieve data.
		 */
		virtual void visitPositions( Key, const PositionVisitor & ) const					= 0;
		virtual void forEachRepresentationRange( Key, const RepresentationVisitor & ) const = 0;
		virtual void fillAtomColors( Key, std::span<PaletteIndex> ) const					= 0;
		virtual void fillResidueColors( Key, std::span<PaletteIndex> ) const				= 0;
	};
} // namespace VTX::Renderer::Source
