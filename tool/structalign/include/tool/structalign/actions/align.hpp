#pragma once

#include <tool/structalign/backend/align.hpp>
#include <util/thread/base_thread.hpp>

namespace VTX::Tool::Structalign::Actions
{
	class Align
	{
	  public:
		Align();
		Align( VTX::Util::Thread::ThreadData );

		void execute( backend::CEAlignParameters );
		void wait();

	  private:
		struct Impl;

		struct Del
		{
			void operator()( Impl * ) const noexcept;
		};

		std::unique_ptr<Impl, Del> _impl = nullptr;
	};
} // namespace VTX::Tool::Structalign::Actions