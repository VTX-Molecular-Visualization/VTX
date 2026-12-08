#include <app/action/selection.hpp>
#include <app/ecs.hpp>
#include <app/system/selection.hpp>
#include <app/system/visibility.hpp>
//
#include <app/action/visibility.hpp>

namespace VTX::App::Action::Visibility
{

	void patchVisibility( const Entity p_ent, Util::Math::BitSet p_atoms )
	{
		auto &		 reg		= REG();
		const auto & visibility = reg.get<System::Visibility>( p_ent );
		if ( visibility.atoms == p_atoms )
		{
			return;
		}

		reg.patch<System::Visibility>(
			p_ent, [ &p_atoms ]( System::Visibility & p_visibility ) { p_visibility.atoms = std::move( p_atoms ); } );

		const auto * const selection = reg.try_get<System::Selection>( p_ent );
		if ( selection == nullptr || selection->atoms.none() )
		{
			return;
		}

		Util::Math::BitSet visibleSelection = selection->atoms;
		visibleSelection &= visibility.atoms;
		Action::Selection::patchSelection( p_ent, std::move( visibleSelection ) );
	}

	void SetVisibleAll::execute( const bool p_visible )
	{
		for ( auto entity : App::REG().view<System::Visibility>() )
		{
			const auto & visibility = REG().get<System::Visibility>( entity );
			patchVisibility( entity, Util::Math::BitSet( visibility.atoms.size(), p_visible ) );
		}
	}

	void SetVisibleSelected::execute( const bool p_visible )
	{
		REG().view<System::Selection, System::Visibility>().each(
			[ p_visible ](
				const Entity p_ent, const System::Selection & p_selection, const System::Visibility & p_visibility )
			{
				if ( p_selection.atoms.any() )
				{
					Util::Math::BitSet current = p_visibility.atoms;
					if ( p_visible )
					{
						current.mergeInPlace( p_selection.atoms );
					}
					else
					{
						current.subtractInPlace( p_selection.atoms );
					}

					patchVisibility( p_ent, std::move( current ) );
				}
			} );
	}

	void SetVisible::execute( const Entity						   p_ent,
							  const Core::Struct::E_SYSTEM_ITEM	   p_item,
							  const Core::Struct::IndexRangeList & p_ranges,
							  const bool						   p_visible )
	{
		const Util::ScopedChrono timer( "App::Action::SetVisible" );

		const auto & visibility = REG().get<System::Visibility>( p_ent );

		if ( p_item == Core::Struct::E_SYSTEM_ITEM::SYSTEM )
		{
			if ( p_visible )
			{
				if ( visibility.atoms.all() )
				{
					return;
				}

				patchVisibility( p_ent, Util::Math::BitSet( visibility.atoms.size(), true ) );
			}
			else
			{
				if ( visibility.atoms.none() )
				{
					return;
				}

				patchVisibility( p_ent, Util::Math::BitSet( visibility.atoms.size() ) );
			}
		}
		else
		{
			const Core::Struct::IndexRangeList atoms   = Helper::System::getAtomRangeList( p_ent, p_item, p_ranges );
			Util::Math::BitSet				   current = visibility.atoms;

			if ( p_visible )
			{
				current.mergeInPlace( atoms );
			}
			else
			{
				current.subtractInPlace( atoms );
			}

			patchVisibility( p_ent, std::move( current ) );
		}
	}
} // namespace VTX::App::Action::Visibility
