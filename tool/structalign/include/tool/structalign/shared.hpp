#pragma once

#include <util/ecs.hpp>

namespace VTX::Tool::Structalign
{
	struct AlignableSystem
	{
		std::string name;
		Entity		system		   = InvalidEntity;
		bool		includeSolvent = false;
	};

	struct StructureAlignmentParameters
	{
		AlignableSystem staticSystem, mobileSystem;
	};
} // namespace VTX::Tool::Structalign