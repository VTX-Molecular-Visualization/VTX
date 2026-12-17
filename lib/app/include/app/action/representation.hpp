#pragma once

#include "app/ecs.hpp"
#include "app/helper/preset.hpp"
#include "app/helper/system.hpp"
#include "app/preset/representation.hpp"
#include "app/system/representation.hpp"
#include "app/system/selection.hpp"
#include <core/struct/topology.hpp>
#include <util/type_traits.hpp>

namespace VTX::App::Action::Representation
{

	/**
	 * @brief Add a representation to a system.
	 */
	struct Add
	{
		void execute(
			const Entity						 p_ent,
			const Core::Struct::E_SYSTEM_ITEM	 p_item,
			const Entity						 p_preset,
			const Core::Struct::IndexRangeList & p_ranges = {}
		)
		{
			auto &						  reg	   = REG();
			[[maybe_unused]] const auto & topology = reg.get<Core::Struct::Topology>( p_ent );
			Core::Struct::IndexRangeList  atoms	   = Helper::System::getAtomRangeList( p_ent, p_item, p_ranges );

			reg.patch<App::System::Representation>(
				p_ent,
				[ & ]( App::System::Representation & p_representation )
				{
					// Merges ranges.
					if ( not p_representation.presetAtoms.contains( p_preset ) )
					{
						p_representation.presetAtoms.emplace( p_preset, Core::Struct::IndexRangeList() );
					}

					[[maybe_unused]] size_t count = 0;
					for ( auto & [ entity, rangeList ] : p_representation.presetAtoms )
					{
						if ( entity == p_preset )
						{
							rangeList.mergeInPlace( atoms );
						}
						else
						{
							rangeList.substractInPlace( atoms );
						}

						count += rangeList.count();
					}

					std::erase_if(
						p_representation.presetAtoms, []( const auto & p_entry ) { return p_entry.second.isEmpty(); }
					);

					assert( count == topology.getAtomCount() );
				}
			);
		}
	};

	/**
	 * @brief Change a representation value.
	 */
	template<VTX::Renderer::E_REPRESENTATION_VALUES S, typename T>
	struct Change
	{
		void execute( const Entity p_e, const T & p_value )
		{
			Helper::Preset::checkEditable( p_e );
			REG().patch<App::Preset::Representation>(
				p_e,
				[ p_value ]( App::Preset::Representation & p_representation )
				{
					if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::HAS_SPHERE )
					{
						p_representation.hasSphere = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::RADIUS_SPHERE_FIXED )
					{
						p_representation.radiusSphereFixed = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::RADIUS_SPHERE_ADD )
					{
						p_representation.radiusSphereAdd = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::IS_SPHERE_RADIUS_FIXED )
					{
						p_representation.isRadiusSphereFixed = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::SPHERE_OPACITY )
					{
						p_representation.sphereOpacity = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::HAS_CYLINDER )
					{
						p_representation.hasCylinder = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::RADIUS_CYLINDER )
					{
						p_representation.radiusCylinder = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::CYLINDER_COLOR_BLENDING )
					{
						p_representation.cylinderColorBlending = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::CYLINDER_OPACITY )
					{
						p_representation.cylinderOpacity = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::HAS_RIBBON )
					{
						p_representation.hasRibbon = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::RIBBON_COLOR_BLENDING )
					{
						p_representation.ribbonColorBlending = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::RIBBON_OPACITY )
					{
						p_representation.ribbonOpacity = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::HAS_SES )
					{
						p_representation.hasSes = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::SES_COMPUTE_MODE )
					{
						p_representation.sesComputeMode = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::SES_PROBE_RADIUS )
					{
						p_representation.sesProbeRadius = p_value;
					}
					else if constexpr ( S == Renderer::E_REPRESENTATION_VALUES::SES_OPACITY )
					{
						p_representation.sesOpacity = p_value;
					}
					else
					{
						static_assert( always_false_v<S>, "Representation::Change: invalid representation value." );
					}

					p_representation.clamp();
				}
			);
		}
	};

	struct AddSelected
	{
		void execute( const Entity p_e )
		{
			REG().view<App::System::Selection, App::System::Representation>().each(
				[ p_e ](
					const Entity p_ent, const App::System::Selection & p_selection, const App::System::Representation &
				)
				{
					const Core::Struct::IndexRangeList ranges = p_selection.atoms.toRangeList<Index>();
					if ( ranges.isEmpty() )
					{
						return;
					}

					Add().execute( p_ent, Core::Struct::E_SYSTEM_ITEM::ATOM, p_e, ranges );
				}
			);
		}
	};
} // namespace VTX::App::Action::Representation
