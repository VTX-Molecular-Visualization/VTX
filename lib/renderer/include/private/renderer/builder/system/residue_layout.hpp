#pragma once

#include "renderer/color.hpp"
#include "renderer/context/context_wrapper.hpp"
#include "renderer/layout/flag.hpp"
#include "renderer/layout/layouts.hpp"
#include "renderer/representation.hpp"
#include <span>
#include <util/uid.hpp>

namespace VTX::Renderer::Builder::System
{
	struct ResidueLayout
	{
		static void allocateInputs( Context::ContextWrapper & p_context, Layouts & p_layouts );

		static void uploadPositions(
			Context::ContextWrapper & p_context,
			Layouts &				  p_layouts,
			const Desc::Handle		  p_handle,
			std::span<const Vec4f>	  p_positions
		);

		static void uploadDirections(
			Context::ContextWrapper & p_context,
			Layouts &				  p_layouts,
			const Desc::Handle		  p_handle,
			std::span<const Vec3f>	  p_directions
		);

		static void uploadTypes(
			Context::ContextWrapper & p_context,
			Layouts &				  p_layouts,
			const Desc::Handle		  p_handle,
			std::span<const uint8_t>  p_types
		);

		static void uploadColors(
			Context::ContextWrapper &	  p_context,
			Layouts &					  p_layouts,
			const Desc::Handle			  p_handle,
			std::span<const PaletteIndex> p_colors
		);

		static void uploadIds(
			Context::ContextWrapper & p_context,
			Layouts &				  p_layouts,
			const Desc::Handle		  p_handle,
			std::span<const UID32>	  p_ids
		);

		static void uploadSelection(
			Context::ContextWrapper &	  p_context,
			Layouts &					  p_layouts,
			const Desc::Handle			  p_handle,
			std::span<const Layout::Flag> p_flags
		);

		static void uploadRepresentations(
			Context::ContextWrapper &			 p_context,
			Layouts &							 p_layouts,
			const Desc::Handle					 p_handle,
			std::span<const RepresentationIndex> p_representations
		);
	};
} // namespace VTX::Renderer::Builder::System
