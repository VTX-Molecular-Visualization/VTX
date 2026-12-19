#include <core/struct/property.hpp>
#include <core/struct/topology.hpp>

namespace VTX::Core::Struct
{
	std::unordered_map<std::string, Core::Struct::PropertyValues> & selectProperty(
		const Core::Struct::E_SYSTEM_ITEM & p_scope,
		Core::Struct::Property &			p_value
	)
	{
		switch ( p_scope )
		{
		case Core::Struct::E_SYSTEM_ITEM::ATOM: return p_value.atoms;
		case Core::Struct::E_SYSTEM_ITEM::MOLECULE: return p_value.molecules;
		case Core::Struct::E_SYSTEM_ITEM::RESIDUE: return p_value.residues;
		case Core::Struct::E_SYSTEM_ITEM::SYSTEM: return p_value.residues;

		default: break;
		}
		return p_value.residues;
	}

	const std::unordered_map<std::string, Core::Struct::PropertyValues> & selectProperty(
		const Core::Struct::E_SYSTEM_ITEM & p_scope,
		const Core::Struct::Property &		p_value
	)
	{
		switch ( p_scope )
		{
		case Core::Struct::E_SYSTEM_ITEM::ATOM: return p_value.atoms;
		case Core::Struct::E_SYSTEM_ITEM::MOLECULE: return p_value.molecules;
		case Core::Struct::E_SYSTEM_ITEM::RESIDUE: return p_value.residues;
		case Core::Struct::E_SYSTEM_ITEM::SYSTEM: return p_value.residues;
		default: break;
		}
		return p_value.residues;
	}
} // namespace VTX::Core::Struct