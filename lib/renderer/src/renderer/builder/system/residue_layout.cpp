#include "renderer/builder/system/residue_layout.hpp"
#include <cassert>

namespace VTX::Renderer::Builder::System
{
	void ResidueLayout::allocateInputs( Context::ContextWrapper & p_context, Layouts & p_layouts )
	{
		p_layouts.residues.resize( p_context );
	}

	void ResidueLayout::uploadPositions(
		Context::ContextWrapper & p_context,
		Layouts &				  p_layouts,
		const Desc::Handle		  p_handle,
		std::span<const Vec4f>	  p_positions
	)
	{
		using namespace Layout;

		assert( p_positions.size() == p_layouts.residues.size( p_handle ) );
		p_layouts.residues.upload<RESIDUE_ATTR::POSITION, Vec4f>( p_context, p_handle, p_positions );
	}

	void ResidueLayout::uploadDirections(
		Context::ContextWrapper & p_context,
		Layouts &				  p_layouts,
		const Desc::Handle		  p_handle,
		std::span<const Vec3f>	  p_directions
	)
	{
		using namespace Layout;

		assert( p_directions.size() == p_layouts.residues.size( p_handle ) );
		p_layouts.residues.upload<RESIDUE_ATTR::DIRECTION, Vec3f>( p_context, p_handle, p_directions );
	}

	void ResidueLayout::uploadTypes(
		Context::ContextWrapper & p_context,
		Layouts &				  p_layouts,
		const Desc::Handle		  p_handle,
		std::span<const uint8_t>  p_types
	)
	{
		using namespace Layout;

		assert( p_types.size() == p_layouts.residues.size( p_handle ) );
		p_layouts.residues.upload<RESIDUE_ATTR::TYPE, uint8_t>( p_context, p_handle, p_types );
	}

	void ResidueLayout::uploadColors(
		Context::ContextWrapper &	  p_context,
		Layouts &					  p_layouts,
		const Desc::Handle			  p_handle,
		std::span<const PaletteIndex> p_colors
	)
	{
		using namespace Layout;

		assert( p_colors.size() == p_layouts.residues.size( p_handle ) );
		p_layouts.residues.upload<RESIDUE_ATTR::COLOR, PaletteIndex>( p_context, p_handle, p_colors );
	}

	void ResidueLayout::uploadIds(
		Context::ContextWrapper & p_context,
		Layouts &				  p_layouts,
		const Desc::Handle		  p_handle,
		std::span<const UID32>	  p_ids
	)
	{
		using namespace Layout;

		assert( p_ids.size() == p_layouts.residues.size( p_handle ) );
		p_layouts.residues.upload<RESIDUE_ATTR::ID, UID32>( p_context, p_handle, p_ids );
	}

	void ResidueLayout::uploadSelection(
		Context::ContextWrapper &	  p_context,
		Layouts &					  p_layouts,
		const Desc::Handle			  p_handle,
		std::span<const Layout::Flag> p_flags
	)
	{
		using namespace Layout;

		assert( p_flags.size() == p_layouts.residues.size( p_handle ) );
		p_layouts.residues.upload<RESIDUE_ATTR::FLAG, Layout::Flag>( p_context, p_handle, p_flags );
	}

	void ResidueLayout::uploadRepresentations(
		Context::ContextWrapper &			 p_context,
		Layouts &							 p_layouts,
		const Desc::Handle					 p_handle,
		std::span<const RepresentationIndex> p_representations
	)
	{
		using namespace Layout;

		assert( p_representations.size() == p_layouts.residues.size( p_handle ) );
		p_layouts.residues.upload<RESIDUE_ATTR::REPRESENTATION, RepresentationIndex>(
			p_context, p_handle, p_representations
		);
	}
} // namespace VTX::Renderer::Builder::System
