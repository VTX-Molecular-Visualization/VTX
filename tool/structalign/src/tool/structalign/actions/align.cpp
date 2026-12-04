#include <app/ecs.hpp>
#include <app/events.hpp>
#include <app/services.hpp>
#include <latch>
#include <optional>
#include <tool/structalign/actions/align.hpp>
#include <util/ecs.hpp>
#include <util/event_hub.hpp>
#include <util/exceptions.hpp>
#include <util/math/matrix.hpp>
#include <util/thread/thread_manager.hpp>

namespace VTX::Tool::Structalign::Actions
{

	struct Align::Impl
	{
		std::optional<VTX::Util::Thread::ThreadData> _threadData = std::nullopt;
		std::latch									 waiter { 1 };
	};

	void Align::Del::operator()( Align::Impl * p_ ) const noexcept { delete p_; }

	Align::Align() : _impl( new Impl() ) {}

	Align::Align( VTX::Util::Thread::ThreadData p_ ) : _impl( new Impl( std::move( p_ ) ) ) {}

	void Align::execute( backend::CEAlignParameters p_params )
	{
		if ( _impl->_threadData )
		{
			_impl->_threadData->thrRef->get().setProgressText( "Computing best alignment ..." );
		}
		backend::CEAlignResults results;

		if ( _impl->_threadData and _impl->_threadData->stopToken.stop_requested() )
		{
			goto theEnd;
		}
		backend::align( p_params, results );

		if ( _impl->_threadData and _impl->_threadData->stopToken.stop_requested() )
		{
			goto theEnd;
		}

		if ( _impl->_threadData )
		{
			_impl->_threadData->thrRef->get().setProgressText( "Moving mobile system ..." );
		}
		App::THREAD().dispatch(
			[ parameters = std::move( p_params ), results = std::move( results ) ]()
			{
				App::REG().patch<Core::Struct::Trajectory>(
					parameters.mobileStructure.entity,
					[ &results ]( Core::Struct::Trajectory & p_traj )
					{
						if ( p_traj.frameCount != 1 )
						{
							throw CommandException( "StructAlign", "Trajectory FrameCount not 1." );
						}
						assert( p_traj.frames.size() > 0 );

						Core::Struct::Frame & mainFrame = p_traj.frames[ 0 ];
						backend::Transformer  transformer { results.transformMatrix };
						for ( auto & it_atomPos : mainFrame )
						{
							transformer.apply( it_atomPos );
						}
					}
				);
				App::HUB().trigger(
					App::Events::TrajectoryCurrentFrameUpdated { parameters.mobileStructure.entity,
																 parameters.mobileStructure.positions }
				);
			}
		);

	theEnd:
		_impl->waiter.count_down();
		return;
	}

	void Align::wait() { _impl->waiter.wait(); }

} // namespace VTX::Tool::Structalign::Actions