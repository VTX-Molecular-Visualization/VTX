#pragma once

#include "renderer/source/key.hpp"
#include <core/struct/mesh.hpp>

namespace VTX::Renderer::Source
{
	/**
	 * @brief Mesh interface for data access.
	 */
	class Mesh
	{
	  public:
		virtual ~Mesh() = default;

		/**
		 * @brief Get the mesh associated with the given key.
		 */
		virtual const Core::Struct::Mesh & mesh( Key ) const = 0;
	};
} // namespace VTX::Renderer::Source
