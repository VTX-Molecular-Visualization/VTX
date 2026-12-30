#pragma once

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

		bool isSphereTransparent   = false;
		bool isCylinderTransparent = false;
		bool isRibbonTransparent   = false;
		bool isSesTransparent	   = false;
	};
} // namespace VTX::Renderer::Cache
