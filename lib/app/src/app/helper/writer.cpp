#include "app/helper/writer.hpp"
#include "app/ecs.hpp"
#include "app/helper/atom_filter.hpp"
#include "app/helper/trajectory.hpp"
#include "app/system/selection.hpp"
#include "app/system/visibility.hpp"
#include <io/writer/system.hpp>

namespace VTX::App::Helper::Writer
{
	namespace
	{
		template<typename T, typename F>
		void write( FilePath p_dest, F p_makeAtomFilter )
		{
			std::vector<VTX::IO::Writer::WriteArgs::System> systems;
			for ( auto it_entity : REG().group<T, Core::Struct::Topology>() )
			{
				systems.emplace_back( VTX::IO::Writer::WriteArgs::System {
					.topology	= &REG().get<Core::Struct::Topology>( it_entity ),
					.atomFilter = p_makeAtomFilter( REG().get<T>( it_entity ) ) } );
				Trajectory::get( it_entity, systems.back().trajectory );
			}

			VTX::IO::Writer::writeFile(
				VTX::IO::Writer::WriteArgs { .destination = std::move( p_dest ), .topologies = std::move( systems ) }
			);
		}
	} // namespace

	void writeSelection( FilePath p_dest )
	{ write<App::System::Selection>( std::move( p_dest ), AtomFilter::selected ); }

	void writeVisible( FilePath p_dest )
	{ write<App::System::Visibility>( std::move( p_dest ), AtomFilter::visible ); }
} // namespace VTX::App::Helper::Writer
