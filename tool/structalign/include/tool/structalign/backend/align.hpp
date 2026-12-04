#ifndef __VTX_TOOL_TOOL_STRUCTALIGN_BACKEND_ALIGN__
#define __VTX_TOOL_TOOL_STRUCTALIGN_BACKEND_ALIGN__

#include <app/system/visibility.hpp>
#include <core/struct/topology.hpp>
#include <core/struct/trajectory.hpp>
#include <util/ecs.hpp>
#include <util/types.hpp>

namespace VTX::Tool::Structalign::backend
{
	/**
	 * @brief struct representing a Structure to be aligned.
	 */
	struct Structure
	{
		Entity												 entity;
		std::reference_wrapper<const Core::Struct::Topology> topology;
		const Core::Struct::FrameView						 positions;
		std::optional<const App::System::Visibility>		 visibility;
		bool												 includeSolvent = false;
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

	/**
	 * @brief Class that borrow Optimus prime wisdom to apply the Mat4f transform to Vec3f vectors.
	 */
	class Transformer
	{
	  public:
		Transformer( const Mat4f & p_transformMatrix );

		inline void apply( Vec3f & p_ ) const noexcept
		{
			p_ -= _translation1;
			p_ = _rotation * p_;
			p_ += _translation2;
		}

	  private:
		Vec3f _translation1;
		Vec3f _translation2;
		Mat3f _rotation;
	};

} // namespace VTX::Tool::Structalign::backend
#endif
