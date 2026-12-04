#ifndef __VTX_TOOL_TOOL_STRUCTALIGN_BACKEND_ALIGN__
#define __VTX_TOOL_TOOL_STRUCTALIGN_BACKEND_ALIGN__

#include <app/system/visibility.hpp>
#include <core/struct/topology.hpp>
#include <core/struct/trajectory.hpp>
#include <util/types.hpp>

namespace VTX::Tool::Structalign::backend
{
	/**
	 * @brief struct representing a Structure to be aligned.
	 */
	struct Structure
	{
		std::reference_wrapper<const Core::Struct::Topology>				 topology;
		const Core::Struct::FrameView										 positions;
		std::optional<std::reference_wrapper<const App::System::Visibility>> visibility;
		bool																 includeSolvent = false;
	};

	struct CEAlignParameters
	{
		Structure staticStructure, mobileStructure;
		float	  d0		 = 3.f;
		float	  d1		 = 4.f;
		uint32_t  windowSize = 8;
		uint32_t  maxGap	 = 30;
		uint32_t  maxPath	 = 20;
	};

	struct CEAlignResults
	{
		Mat4f	 transformMatrix;
		float	 rmsd				= -1.f;
		uint32_t alignResidueNumber = 0;
	};

	void align( const CEAlignParameters & p_params, CEAlignResults & p_results );
} // namespace VTX::Tool::Structalign::backend
#endif
