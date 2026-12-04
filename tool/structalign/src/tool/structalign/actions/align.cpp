#include <app/ecs.hpp>
#include <app/services.hpp>
#include <optional>
#include <tool/structalign/actions/align.hpp>
#include <util/ecs.hpp>
#include <util/thread/thread_manager.hpp>

namespace VTX::Tool::Structalign::Actions
{
	struct Align::Impl
	{
		std::optional<VTX::Util::Thread::ThreadData> _threadData = std::nullopt;
	};

	void Align::Del::operator()( Align::Impl * p_ ) const noexcept { delete p_; }

	Align::Align() : _impl( new Impl() ) {}

	Align::Align( VTX::Util::Thread::ThreadData p_ ) : _impl( new Impl( std::move( p_ ) ) ) {}

	void Align::execute( backend::CEAlignParameters p_params )
	{
		backend::CEAlignResults results;
		if ( _impl->_threadData )
		{
			if ( _impl->_threadData->stopToken.stop_requested() )
			{
				goto theEnd;
			}
		}
		backend::align( p_params, results );
		App::THREAD().dispatch( [ event = std::move( results ) ]() { 
		

			} );

	theEnd:
		return;
	}

	void Align::wait() {}

} // namespace VTX::Tool::Structalign::Actions