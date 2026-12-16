#pragma once

#include "base_layout.hpp"
#include <string_view>

namespace VTX::Renderer::Layout
{
	enum struct RESIDUE_ATTR : uint8_t
	{
		POSITION,
		DIRECTION,
		TYPE,
		COLOR,
		ID,
		FLAG,
		REPRESENTATION
	};

	class Residues : public BaseLayout<RESIDUE_ATTR>
	{
	  public:
		Residues() :
			BaseLayout( {
				{ Desc::Key { RESIDUES_POSITIONS }, Desc::E_TYPE::VEC4F, Desc::Key { "residuePositions" } },
				{ Desc::Key { RESIDUES_DIRECTIONS }, Desc::E_TYPE::VEC3F, Desc::Key { "residueDirections" } },
				{ Desc::Key { RESIDUES_TYPES }, Desc::E_TYPE::UBYTE, Desc::Key { "residueTypes" } },
				{ Desc::Key { RESIDUES_COLORS }, Desc::E_TYPE::USHORT, Desc::Key { "residueColors" } },
				{ Desc::Key { RESIDUES_IDS }, Desc::E_TYPE::UINT, Desc::Key { "residueIds" } },
				{ Desc::Key { RESIDUES_FLAGS }, Desc::E_TYPE::UBYTE, Desc::Key { "residueFlags" } },
				{ Desc::Key { RESIDUES_REPRESENTATIONS }, Desc::E_TYPE::UBYTE, Desc::Key { "residueRepresentations" } },
			} )
		{
		}

	  private:
		static constexpr std::string_view RESIDUES_POSITIONS	   = "Residues.Positions";
		static constexpr std::string_view RESIDUES_DIRECTIONS	   = "Residues.Directions";
		static constexpr std::string_view RESIDUES_TYPES		   = "Residues.Types";
		static constexpr std::string_view RESIDUES_COLORS		   = "Residues.Colors";
		static constexpr std::string_view RESIDUES_IDS			   = "Residues.Ids";
		static constexpr std::string_view RESIDUES_FLAGS		   = "Residues.Flags";
		static constexpr std::string_view RESIDUES_REPRESENTATIONS = "Residues.Representations";
	};
} // namespace VTX::Renderer::Layout
