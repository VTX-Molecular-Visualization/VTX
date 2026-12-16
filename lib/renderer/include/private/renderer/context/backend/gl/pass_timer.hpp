#pragma once

#include "include_opengl.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace VTX::Renderer::Context::Backend::GL
{
	/**
	 * @brief Timer to measure GPU time for each pass.
	 */
	class PassTimer
	{
	  public:
		/**
		 * @brief Constructors.
		 */
		PassTimer()								   = default;
		PassTimer( const PassTimer & )			   = delete;
		PassTimer & operator=( const PassTimer & ) = delete;
		~PassTimer();

		/**
		 * @brief Begin a new frame.
		 */
		void beginFrame();

		/**
		 * @brief Begin a pass.
		 */
		void begin( const std::string & p_pass );

		/**
		 * @brief End a pass.
		 */
		void end();

	  private:
		/**
		 * @brief Latency, to not block until result is available.
		 */
		static constexpr size_t FRAME_LATENCY = 4;

		/**
		 * @brief Frame count.
		 */
		static constexpr uint32_t REPORT_FRAMES = 120;

		/**
		 * @brief Query for a pass.
		 */
		struct Query
		{
			std::string pass;
			GLuint		start = 0;
			GLuint		end	  = 0;
		};

		/**
		 * @brief Frame data.
		 */
		struct Frame
		{
			std::vector<Query> queries;
			size_t			   count	  = 0;
			GLint64			   submitTime = 0;
			uint64_t		   number	  = 0;
		};

		/**
		 * @brief Accumulator for a pass.
		 */
		struct Accumulator
		{
			std::string pass;
			uint64_t	nanoseconds = 0;
			uint32_t	samples		= 0;
		};

		/**
		 * @brief Frame data circular buffer.
		 */
		std::array<Frame, FRAME_LATENCY> _frames;

		/**
		 * @brief Current frame index.
		 */
		size_t _frameIndex = 0;

		/**
		 * @brief Frame number.
		 */
		uint64_t _frameNumber = 0;

		/**
		 * @brief Measuring state.
		 */
		bool _measuring = false;

		/**
		 * @brief Accumulators for each pass.
		 */
		std::vector<Accumulator> _accumulators;

		/**
		 * @brief Collected frames count.
		 */
		uint32_t _collectedFrames = 0;

		/**
		 * @brief Durations.
		 */
		uint64_t _totalNanoseconds = 0;
		uint64_t _queueNanoseconds = 0;

		/**
		 * @brief Timestamps.
		 */
		GLuint64 _firstFrameStart = 0;
		GLuint64 _lastFrameStart  = 0;

		/**
		 * @brief Frame numbers.
		 */
		uint64_t _firstFrameNumber = 0;
		uint64_t _lastFrameNumber  = 0;

		/**
		 * @brief Collect data from a frame.
		 */
		void _collect( const Frame & p_frame );

		/**
		 * @brief Check if a frame is available.
		 */
		static bool _isAvailable( const Frame & p_frame );

		/**
		 * @brief Report data.
		 */
		void _report();
	};
} // namespace VTX::Renderer::Context::Backend::GL
