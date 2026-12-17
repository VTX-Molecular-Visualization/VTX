#pragma once

#include <util/types.hpp>
#include <vector>

namespace VTX::Renderer::Cache
{
	struct Voxel
	{
		std::vector<Vec3f> mins;
		std::vector<Vec3f> maxs;
	};
} // namespace VTX::Renderer::Cache
