#include "renderer/builder/system/atom_layout.hpp"
#include <cassert>

namespace VTX::Renderer::Builder::System
{
	void AtomLayout::allocateInputs( Context::ContextWrapper & p_context, Layouts & p_layouts )
	{
		p_layouts.atoms.resize( p_context );
	}

	void AtomLayout::uploadPositions(
		Context::ContextWrapper & p_context,
		Layouts &				  p_layouts,
		const Desc::Handle		  p_handle,
		std::span<const Vec3f>	  p_positions
	)
	{
		using namespace Layout;

		assert( p_positions.size() == p_layouts.atoms.size( p_handle ) );
		p_layouts.atoms.upload<ATOM_ATTR::POSITION, Vec3f>( p_context, p_handle, p_positions );
	}

	void AtomLayout::uploadColors(
		Context::ContextWrapper &	  p_context,
		Layouts &					  p_layouts,
		const Desc::Handle			  p_handle,
		std::span<const PaletteIndex> p_colors
	)
	{
		using namespace Layout;

		assert( p_colors.size() == p_layouts.atoms.size( p_handle ) );
		p_layouts.atoms.upload<ATOM_ATTR::COLOR, PaletteIndex>( p_context, p_handle, p_colors );
	}

	void AtomLayout::uploadSymbols(
		Context::ContextWrapper &					 p_context,
		Layouts &									 p_layouts,
		const Desc::Handle							 p_handle,
		std::span<const Core::ChemDB::Atom::SYMBOL> p_symbols
	)
	{
		using namespace Layout;

		assert( p_symbols.size() == p_layouts.atoms.size( p_handle ) );
		p_layouts.atoms.upload<ATOM_ATTR::SYMBOL, Core::ChemDB::Atom::SYMBOL>( p_context, p_handle, p_symbols );
	}

	void AtomLayout::uploadIds(
		Context::ContextWrapper & p_context,
		Layouts &				  p_layouts,
		const Desc::Handle		  p_handle,
		std::span<const UID32>	  p_ids
	)
	{
		using namespace Layout;

		assert( p_ids.size() == p_layouts.atoms.size( p_handle ) );
		p_layouts.atoms.upload<ATOM_ATTR::ID, UID32>( p_context, p_handle, p_ids );
	}

	void AtomLayout::uploadSelection(
		Context::ContextWrapper &	  p_context,
		Layouts &					  p_layouts,
		const Desc::Handle			  p_handle,
		std::span<const Layout::Flag> p_flags
	)
	{
		using namespace Layout;

		assert( p_flags.size() == p_layouts.atoms.size( p_handle ) );
		p_layouts.atoms.upload<ATOM_ATTR::FLAG, Layout::Flag>( p_context, p_handle, p_flags );
	}

	void AtomLayout::uploadRepresentations(
		Context::ContextWrapper &			 p_context,
		Layouts &							 p_layouts,
		const Desc::Handle					 p_handle,
		std::span<const RepresentationIndex> p_representations
	)
	{
		using namespace Layout;

		assert( p_representations.size() == p_layouts.atoms.size( p_handle ) );
		p_layouts.atoms.upload<ATOM_ATTR::REPRESENTATION, RepresentationIndex>(
			p_context, p_handle, p_representations
		);
	}
} // namespace VTX::Renderer::Builder::System
