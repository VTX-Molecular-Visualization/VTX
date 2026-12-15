#pragma once

#include "base_layout.hpp"
#include <string_view>

namespace VTX::Renderer::Layout
{
	enum struct ATOM_ATTR : uint8_t
	{
		POSITION,
		COLOR,
		SYMBOL,
		ID, // TODO: remove and use gl_DrawID/gl_VertexID?
		FLAG, // TODO: no more use this for visibility.
		REPRESENTATION
	};

	class Atoms : public BaseLayout<ATOM_ATTR>
	{
	  public:
		static constexpr std::string_view ATOMS_POSITIONS		= "Atoms.Positions";
		static constexpr std::string_view ATOMS_COLORS			= "Atoms.Colors";
		static constexpr std::string_view ATOMS_SYMBOLS			= "Atoms.Symbols";
		static constexpr std::string_view ATOMS_IDS				= "Atoms.Ids";
		static constexpr std::string_view ATOMS_FLAGS			= "Atoms.Flags";
		static constexpr std::string_view ATOMS_REPRESENTATIONS = "Atoms.Representations";

		static constexpr Desc::Binding BINDING_ATOMS_COLORS = 8;
		static constexpr Desc::Binding BINDING_ATOMS_FLAGS	= 9;

		Atoms() :
			BaseLayout( {
				{ Desc::Key { ATOMS_POSITIONS }, Desc::E_TYPE::VEC3F, Desc::Key { "atomPositions" } },
				{ Desc::Key { ATOMS_COLORS }, Desc::E_TYPE::USHORT, Desc::Key { "atomColors" } },
				{ Desc::Key { ATOMS_SYMBOLS }, Desc::E_TYPE::UBYTE, Desc::Key { "atomSymbols" } },
				{ Desc::Key { ATOMS_IDS }, Desc::E_TYPE::UINT, Desc::Key { "atomIds" } },
				{ Desc::Key { ATOMS_FLAGS }, Desc::E_TYPE::UBYTE, Desc::Key { "atomFlags" } },
				{ Desc::Key { ATOMS_REPRESENTATIONS }, Desc::E_TYPE::UBYTE, Desc::Key { "atomRepresentations" } },
			} )
		{
		}
	};
} // namespace VTX::Renderer::Layout
