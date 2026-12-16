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
		++_frameNumber;

		const size_t next  = ( _frameIndex + 1 ) % FRAME_LATENCY;
		Frame &		 frame = _frames[ next ];
		if ( not _isAvailable( frame ) )
		{
			_measuring = false;
			return;
		}

		_frameIndex = next;
		_collect( frame );
		frame.count	 = 0;
		frame.number = _frameNumber;
		glGetInteger64v( GL_TIMESTAMP, &frame.submitTime );
		_measuring = true;
	}

	void PassTimer::begin( const std::string & p_pass )
	{
		if ( not _measuring )
		{
			return;
		}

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
		if ( not _measuring )
		{
			return;
		}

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

		GLuint64 frameStart = 0;
		for ( size_t i = 0; i < p_frame.count; ++i )
		{
			const Query & query		= p_frame.queries[ i ];
			GLuint64	  startTime = 0;
			GLuint64	  endTime	= 0;
			glGetQueryObjectui64v( query.start, GL_QUERY_RESULT, &startTime );
			glGetQueryObjectui64v( query.end, GL_QUERY_RESULT, &endTime );
			if ( i == 0 )
			{
				frameStart = startTime;
			}

			auto it = std::ranges::find( _accumulators, query.pass, &Accumulator::pass );
			if ( it == _accumulators.end() )
			{
				it = _accumulators.insert( _accumulators.end(), Accumulator { query.pass } );
			}
			const GLuint64 duration = endTime > startTime ? endTime - startTime : 0;
			it->nanoseconds += duration;
			++it->samples;
			_totalNanoseconds += duration;
		}

		const GLuint64 submitTime = static_cast<GLuint64>( p_frame.submitTime );
		_queueNanoseconds += frameStart > submitTime ? frameStart - submitTime : 0;
		if ( _collectedFrames == 0 )
		{
			_firstFrameStart  = frameStart;
			_firstFrameNumber = p_frame.number;
		}
		_lastFrameStart	 = frameStart;
		_lastFrameNumber = p_frame.number;

		++_collectedFrames;
		if ( _collectedFrames == REPORT_FRAMES )
		{
			_report();
		}
	}

	bool PassTimer::_isAvailable( const Frame & p_frame )
	{
		if ( p_frame.count == 0 )
		{
			return true;
		}

		GLuint available = GL_FALSE;
		glGetQueryObjectuiv( p_frame.queries[ p_frame.count - 1 ].end, GL_QUERY_RESULT_AVAILABLE, &available );
		return available == GL_TRUE;
	}

	void PassTimer::_report()
	{
		const double frames = static_cast<double>( _collectedFrames );
		VTX_INFO( "[GPU] Average over {} frames:", _collectedFrames );
		for ( Accumulator & accumulator : _accumulators )
		{
			if ( accumulator.samples == 0 )
			{
				continue;
			}

			const double milliseconds
				= static_cast<double>( accumulator.nanoseconds ) / static_cast<double>( accumulator.samples ) * 1e-6;
			VTX_INFO( "[GPU] {:<24} {:.3f} ms", accumulator.pass, milliseconds );

			accumulator.nanoseconds = 0;
			accumulator.samples		= 0;
		}
		VTX_INFO( "[GPU] {:<24} {:.3f} ms", "Total", static_cast<double>( _totalNanoseconds ) / frames * 1e-6 );

		const double   queue	  = static_cast<double>( _queueNanoseconds ) / frames * 1e-6;
		const GLuint64 elapsed	  = _lastFrameStart > _firstFrameStart ? _lastFrameStart - _firstFrameStart : 0;
		const uint64_t frameCount = _lastFrameNumber - _firstFrameNumber;
		const double   period
			= frameCount > 0 ? static_cast<double>( elapsed ) / static_cast<double>( frameCount ) * 1e-6 : 0.;
		VTX_INFO( "[GPU] {:<24} {:.3f} ms", "Frame period", period );
		VTX_INFO(
			"[GPU] {:<24} {:.3f} ms (~{:.1f} frames)", "Queue latency", queue, period > 0. ? queue / period : 0.
		);

		_totalNanoseconds = 0;
		_queueNanoseconds = 0;
		_collectedFrames  = 0;
	}
} // namespace VTX::Renderer::Context::Backend::GL
