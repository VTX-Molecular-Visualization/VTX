#pragma once

#include "renderer/cache/transparency.hpp"
#include "renderer/representation.hpp"

namespace VTX::Renderer::Cache
{
	struct Representation
	{
		VTX::Renderer::Representation data;

		bool showSphere	  = false;
		bool showCylinder = false;
		bool showRibbon	  = false;
		bool showSes	  = false;

		Transparency transparency;
	};
} // namespace VTX::Renderer::Cache
