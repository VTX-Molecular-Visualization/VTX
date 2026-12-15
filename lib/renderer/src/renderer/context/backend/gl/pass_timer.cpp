#include "renderer/context/backend/gl/pass_timer.hpp"
#include <algorithm>
#include <util/logger.hpp>

namespace VTX::Renderer::Context::Backend::GL
{
	PassTimer::~PassTimer()
	{
		for ( Frame & frame : _frames )
		{
			for ( Query & query : frame.queries )
			{
				glDeleteQueries( 1, &query.start );
				glDeleteQueries( 1, &query.end );
			}
		}
	}

	void PassTimer::beginFrame()
	{
		_frameIndex	  = ( _frameIndex + 1 ) % FRAME_LATENCY;
		Frame & frame = _frames[ _frameIndex ];
		_collect( frame );
		frame.count = 0;
	}

	void PassTimer::begin( const std::string & p_pass )
	{
		Frame & frame = _frames[ _frameIndex ];
		if ( frame.count == frame.queries.size() )
		{
			Query & query = frame.queries.emplace_back();
			glCreateQueries( GL_TIMESTAMP, 1, &query.start );
			glCreateQueries( GL_TIMESTAMP, 1, &query.end );
		}

		Query & query = frame.queries[ frame.count ];
		query.pass	  = p_pass;
		glQueryCounter( query.start, GL_TIMESTAMP );
	}

	void PassTimer::end()
	{
		Frame & frame = _frames[ _frameIndex ];
		if ( frame.count == frame.queries.size() )
		{
			return;
		}

		glQueryCounter( frame.queries[ frame.count ].end, GL_TIMESTAMP );
		++frame.count;
	}

	void PassTimer::_collect( const Frame & p_frame )
	{
		if ( p_frame.count == 0 )
		{
			return;
		}

		GLint available = GL_FALSE;
		glGetQueryObjectiv( p_frame.queries[ p_frame.count - 1 ].end, GL_QUERY_RESULT_AVAILABLE, &available );
		if ( available != GL_TRUE )
		{
			return;
		}

		for ( size_t i = 0; i < p_frame.count; ++i )
		{
			const Query & query		= p_frame.queries[ i ];
			GLuint64	  startTime = 0;
			GLuint64	  endTime	= 0;
			glGetQueryObjectui64v( query.start, GL_QUERY_RESULT, &startTime );
			glGetQueryObjectui64v( query.end, GL_QUERY_RESULT, &endTime );

			auto it = std::ranges::find( _accumulators, query.pass, &Accumulator::pass );
			if ( it == _accumulators.end() )
			{
				it = _accumulators.insert( _accumulators.end(), Accumulator { query.pass } );
			}
			it->nanoseconds += endTime > startTime ? endTime - startTime : 0;
			++it->samples;
		}

		++_collectedFrames;
		if ( _collectedFrames == REPORT_FRAMES )
		{
			_report();
		}
	}

	void PassTimer::_report()
	{
		double total = 0.;
		VTX_INFO( "[GPU] Average over {} frames:", _collectedFrames );
		for ( Accumulator & accumulator : _accumulators )
		{
			if ( accumulator.samples == 0 )
			{
				continue;
			}

			const double milliseconds
				= static_cast<double>( accumulator.nanoseconds ) / static_cast<double>( accumulator.samples ) * 1e-6;
			total += milliseconds;
			VTX_INFO( "[GPU] {:<24} {:.3f} ms", accumulator.pass, milliseconds );

			accumulator.nanoseconds = 0;
			accumulator.samples		= 0;
		}
		VTX_INFO( "[GPU] {:<24} {:.3f} ms", "Total", total );

		_collectedFrames = 0;
	}
} // namespace VTX::Renderer::Context::Backend::GL
