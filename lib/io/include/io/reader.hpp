#pragma once

#include "io/constants.hpp"
#include "io/metadata.hpp"
#include <core/struct/molecule.hpp>
#include <core/struct/trajectory.hpp>
#include <memory>
#include <string>
#include <util/math/aabb.hpp>
#include <util/math/grid.hpp>
#include <util/thread/base_thread.hpp>
#include <util/types.hpp>
#include <vector>

namespace VTX::Core::Struct
{
	struct Topology;
} // namespace VTX::Core::Struct

namespace VTX::Core::ChemDB::Category
{
	struct Dictionary;
}

namespace VTX::IO
{
	using MemoryBuffer = std::string;
	using FrameIndex   = size_t;
	using StopToken	   = VTX::Util::Thread::StopToken;

	class SystemReader
	{
	  public:
		SystemReader() = delete;
		SystemReader( const FilePath &, READER_OPTION, const StopToken & );
		SystemReader( MemoryBuffer &&, const VTX::FilePath &, READER_OPTION, const StopToken & );

		size_t frameCount() const;

		/**
		 * @brief Read topology and metadata.
		 */
		void get(
			const VTX::Core::ChemDB::Category::Dictionary &,
			VTX::Core::Struct::Topology &,
			Metadata &,
			VTX::Core::Struct::Molecules &
		);
		void get(
			const VTX::Core::ChemDB::Category::Dictionary &,
			VTX::Core::Struct::Topology &,
			Metadata &,
			VTX::Util::Math::AABB &,
			VTX::Util::Math::Grid<Index> &,
			VTX::Core::Struct::Molecules &
		);

		/**
		 * @brief Read position-related data.
		 */
		void get( VTX::Core::Struct::Frame &, FrameIndex = 0 );

		/**
		 * @brief Free memory.
		 */
		void releaseTopologyData();

		/**
		 * @brief Set index mapping.
		 */
		void setAtomOriginalIndexes( std::vector<Index> );

		/**
		 * @brief Stop token.
		 */
		void set( const StopToken & ) noexcept;

	  private:
		struct Impl;

		struct Del
		{
			void operator()( Impl * ) noexcept;
		};

		std::unique_ptr<Impl, Del> _impl = nullptr;
	};

} // namespace VTX::IO
