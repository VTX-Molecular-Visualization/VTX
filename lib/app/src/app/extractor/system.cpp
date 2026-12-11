#include "app/extractor/system.hpp"
#include "app/action/camera.hpp"
#include "app/ecs.hpp"
#include "app/events.hpp"
#include "app/generic/name.hpp"
#include "app/helper/preset.hpp"
#include "app/helper/trajectory.hpp"
#include "app/services.hpp"
#include "app/system/color.hpp"
#include "app/system/molecule.hpp"
#include "app/system/representation.hpp"
#include "app/system/selection.hpp"
#include "app/system/uid.hpp"
#include "app/system/visibility.hpp"
#include "app/trajectory/loader.hpp"
#include "app/trajectory/player.hpp"
#include "app/trajectory/types.hpp"
#include "app/uid/uid_manager.hpp"
#include <core/struct/topology.hpp>
#include <core/struct/trajectory.hpp>
#include <fmt/format.h>
#include <io/metadata.hpp>
#include <io/reader.hpp>
#include <limits>
#include <memory>
#include <optional>
#include <renderer/representation.hpp>
#include <stdexcept>
#include <util/action_manager.hpp>
#include <util/event_hub.hpp>
#include <util/math/aabb.hpp>
#include <util/math/grid.hpp>
#include <util/math/transform.hpp>
#include <util/thread/thread_manager.hpp>
#include <utility>

namespace VTX::App::Extractor
{
	namespace
	{
		struct Pending
		{
			std::optional<Entity>								   entity;
			bool												   onlyTrajectory = false;
			FilePath											   sourcePath;
			IO::READER_OPTION									   readerOption = IO::READER_OPTION::ALL;
			TrajectoryBufferSettings							   trajectoryBufferSettings;
			std::optional<std::string>							   buffer;
			std::optional<IO::SystemReader>						   reader;
			Core::Struct::Topology								   topology;
			Core::Struct::Molecules								   molecule;
			IO::Metadata										   metadata;
			Util::Math::AABB									   aabb;
			Util::Math::Grid<Index>								   atomGrid;
			Core::Struct::Trajectory							   trajectory;
			std::optional<App::Trajectory::Player>				   trajectoryPlayer;
			std::optional<App::Trajectory::TRAJECTORY_BUFFER_MODE> trajectoryBufferMode;
		};
	} // namespace

	namespace
	{
		void deliver( Pending & p_data );

		/**
		 * @brief Event triggered with the end of the deliver free function.
		 */
		struct EntityDelivered
		{
			Entity entity;
		};

	} // namespace

	struct System::Data
	{
		Pending data;
	};

	System::System( FilePath p_path, IO::READER_OPTION p_options, const TrajectoryBufferSettings p_bufferSettings ) :
		_attributesPtr( std::make_shared<Data>() )
	{
		_attributesPtr->data.sourcePath				  = std::move( p_path );
		_attributesPtr->data.readerOption			  = p_options;
		_attributesPtr->data.trajectoryBufferSettings = p_bufferSettings;
	}

	System::System(
		FilePath					   p_path,
		std::string &&				   p_buffer,
		IO::READER_OPTION			   p_options,
		const TrajectoryBufferSettings p_bufferSettings
	) : System( std::move( p_path ), p_options, p_bufferSettings )
	{ _attributesPtr->data.buffer = std::move( p_buffer ); }

	System::System(
		const Entity				   p_entity,
		FilePath					   p_path,
		IO::READER_OPTION			   p_options,
		const TrajectoryBufferSettings p_bufferSettings
	) : System( std::move( p_path ), p_options, p_bufferSettings )
	{
		_attributesPtr->data.entity			= p_entity;
		_attributesPtr->data.onlyTrajectory = true;
	}

	uint System::operator()(
		const Util::Thread::StopToken &				p_stopToken,
		const Util::Thread::OptionalThreadReference p_thread
	)
	{
		auto & pendingData = _attributesPtr->data;

		if ( p_thread )
		{
			p_thread.value().get().setProgressText(
				fmt::format( "Reading {}...", pendingData.sourcePath.filename().string() )
			);
		}

		if ( p_stopToken.stop_requested() )
		{
			return 0;
		}

		if ( pendingData.buffer )
		{
			pendingData.reader.emplace(
				std::move( pendingData.buffer.value() ), pendingData.sourcePath, pendingData.readerOption, p_stopToken
			);
		}
		else
		{
			pendingData.reader.emplace( pendingData.sourcePath, pendingData.readerOption, p_stopToken );
		}
		if ( not pendingData.onlyTrajectory )
		{
			pendingData.reader->get(
				ECS::getCtx<Core::ChemDB::Category::Dictionary>(),
				pendingData.topology,
				pendingData.metadata,
				pendingData.aabb,
				pendingData.atomGrid,
				pendingData.molecule
			);
		}
		else if ( pendingData.entity )
		{
			if ( p_stopToken.stop_requested() )
			{
				return 0;
			}

			std::optional<std::vector<Index>> atomOriginalIndexes;
			THREAD().synchronize(
				[ entity = *pendingData.entity, &atomOriginalIndexes ]()
				{
					if ( const auto * const topology = REG().try_get<Core::Struct::Topology>( entity ) )
					{
						atomOriginalIndexes = topology->atomOriginalIndexes;
					}
				}
			);

			if ( atomOriginalIndexes )
			{
				pendingData.reader->setAtomOriginalIndexes( std::move( *atomOriginalIndexes ) );
			}
		}

		if ( p_stopToken.stop_requested() )
		{
			return 0;
		}

		pendingData.trajectory.frameCount = pendingData.reader->frameCount();
		if ( pendingData.trajectory.frameCount == 0 )
		{
			throw std::runtime_error( "Trajectory contains no frame." );
		}
		if ( pendingData.trajectory.frameCount > std::numeric_limits<uint>::max() )
		{
			throw std::length_error( "Trajectory frame count exceeds the supported range." );
		}
		Core::Struct::Frame firstFrame;
		pendingData.reader->get( firstFrame, 0 );
		pendingData.reader->releaseTopologyData();
		if ( pendingData.trajectory.frameCount > 1 )
		{
			pendingData.trajectoryBufferMode.emplace(
				pendingData.trajectoryBufferSettings.selectMode( firstFrame.size(), pendingData.trajectory.frameCount )
			);
		}
		const size_t frameStorageCount = pendingData.trajectoryBufferMode
											 ? pendingData.trajectoryBufferSettings.getStorageFrameCount(
												   *pendingData.trajectoryBufferMode, pendingData.trajectory.frameCount
											   )
											 : pendingData.trajectory.frameCount;
		pendingData.trajectory.frames.resize( frameStorageCount );
		pendingData.trajectory.frames[ 0 ] = std::move( firstFrame );
		if ( pendingData.trajectory.frameCount > 1 )
		{
			pendingData.trajectoryPlayer.emplace();
			pendingData.trajectoryPlayer->player.setStepCount( static_cast<uint>( pendingData.trajectory.frameCount ) );
		}

		if ( p_stopToken.stop_requested() )
		{
			return 0;
		}

		// At first it was implemented while reading, in the IO module. But the problem is that bonds could be
		// recomputed and it would spread code specific to molecules all over the place. After some trial, the results
		// were not satisfying so a all-contained do-it-all free function is the implementation that was kept.
		App::System::parseMolecules( pendingData.topology, pendingData.molecule );

		if ( p_stopToken.stop_requested() )
		{
			return 0;
		}

		THREAD().synchronize( [ &pendingData ]() { deliver( pendingData ); } );
		return 0;
	}

	namespace
	{
		void addTrajectory( const Entity & p_entity, Pending & p_data )
		{
			auto & registry = REG();
			registry.remove<App::Trajectory::Loader>( p_entity );
			registry.remove<App::Trajectory::Player>( p_entity );
			registry.emplace_or_replace<Core::Struct::Trajectory>( p_entity, std::move( p_data.trajectory ) );

			if ( p_data.trajectoryBufferMode && p_data.trajectoryPlayer && p_data.reader )
			{
				registry.emplace<App::Trajectory::Player>( p_entity, std::move( *p_data.trajectoryPlayer ) );
				registry.emplace<App::Trajectory::Loader>(
					p_entity,
					THREAD().createThread<App::Thread::TrajectoryLoader>(
						std::move( *p_data.reader ), *p_data.trajectoryBufferMode
					),
					*p_data.trajectoryBufferMode
				);
			}
		}

		void create( Pending & p_data )
		{
			auto & reg = REG();

			// Add components.
			auto   p_entity = reg.create();
			auto & data		= reg.emplace<Core::Struct::Topology>( p_entity, std::move( p_data.topology ) );
			reg.emplace<IO::Metadata>( p_entity, std::move( p_data.metadata ) );
			reg.emplace<Util::Math::Transform>( p_entity );
			reg.emplace<Core::Struct::Molecules>( p_entity, std::move( p_data.molecule ) );
			auto & aabb = reg.emplace<Util::Math::AABB>( p_entity, p_data.aabb );
			reg.emplace<Util::Math::Grid<Index>>( p_entity, std::move( p_data.atomGrid ) );
			auto & uid = reg.emplace<App::System::UID>( p_entity );

			auto & visibility	  = reg.emplace<App::System::Visibility>( p_entity );
			auto & selection	  = reg.emplace<App::System::Selection>( p_entity );
			auto & representation = reg.emplace<App::System::Representation>( p_entity );
			auto & color		  = reg.emplace<App::System::Color>( p_entity );

			// UIDs: get from UID manager.
			auto & uidManager = App::UID();
			uid.residues	  = uidManager.getPickingPool().registerRange( data.getResidueCount() );
			uid.atoms		  = uidManager.getPickingPool().registerRange( data.getAtomCount() );

			addTrajectory( p_entity, p_data );

			// Visibillity: all visible.
			visibility.atoms = Util::Math::BitSet( data.getAtomCount(), true );

			// Selection: nothing selected.
			selection.atoms = Util::Math::BitSet( data.getAtomCount() );

			// Color: set default color scheme.
			color.colorSchemeAtoms[ Renderer::E_COLOR_SCHEME::ATOM ]
				= Core::Struct::IndexRangeList( data.getAtomRange() );
			color.colorSchemeSecondaryStructureResidues[ Renderer::E_COLOR_SCHEME_SECONDARY_STRUCTURE::STRUCTURE ]
				= Core::Struct::IndexRangeList( Core::Struct::IndexRange::fromFirstCount( 0, data.getResidueCount() ) );

			// Representation: set default representation.
			// TODO: configure default representation in settings?
			representation.presetAtoms[ *Helper::Preset::getDefault<Renderer::Representation>() ]
				= Core::Struct::IndexRangeList( data.getAtomRange() );

			// Trigger system load.
			HUB().trigger<Events::SystemLoad>( { p_entity } );

			// Orient.
			ACTION().execute<Action::Camera::Orient>( aabb );
		}

		void deliver( Pending & p_data )
		{
			if ( p_data.onlyTrajectory && p_data.entity )
			{
				if ( not REG().valid( *p_data.entity ) || not REG().all_of<Core::Struct::Topology>( *p_data.entity ) )
				{
					throw std::runtime_error(
						fmt::format( "Cannot associate {}: system is no longer available.", p_data.sourcePath.string() )
					);
				}

				auto &		 topology		  = REG().get<Core::Struct::Topology>( p_data.entity.value() );
				const size_t pendingAtomCount = p_data.trajectory.getAtomCount();

				if ( topology.getAtomCount() == pendingAtomCount )
				{
					addTrajectory( *p_data.entity, p_data );

					if ( REG().all_of<App::System::UID>( *p_data.entity ) )
					{
						App::Helper::Trajectory::visitCurrentFrame(
							*p_data.entity,
							[ entity = *p_data.entity ]( const Core::Struct::FrameView p_frame )
							{ HUB().trigger<Events::TrajectoryCurrentFrameChange>( { entity, p_frame } ); }
						);
					}
				}
				else
				{
					throw std::runtime_error(
						fmt::format(
							"File {} has different atom count. ({}/{})",
							p_data.sourcePath.string(),
							topology.getAtomCount(),
							pendingAtomCount
						)
					);
				}
			}
			else
			{
				create( p_data );
			}
		}
	} // namespace
} // namespace VTX::App::Extractor
