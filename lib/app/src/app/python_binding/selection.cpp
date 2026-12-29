#include "app/python_binding/selection.hpp"
#include "app/action/color.hpp"
#include "app/action/representation.hpp"
#include "app/action/selection.hpp"
#include "app/action/visibility.hpp"
#include "app/python_binding/preset/helpers.hpp"
#include "app/python_binding/preset/types.hpp"
#include "app/python_binding/topology/actions.hpp"
#include "app/python_binding/topology/types.hpp"
#include "app/system/color.hpp"
#include "app/system/selection.hpp"
#include <cmath>
#include <core/struct/topology.hpp>
#include <optional>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <python_binding/binding/helper.hpp>
#include <renderer/color.hpp>
#include <string>
#include <vector>

namespace VTX::App::PythonBinding
{
	namespace
	{
		using SystemItem = Core::Struct::E_SYSTEM_ITEM;

		struct SelectionView
		{
			std::vector<Topology::System> getSystems() const;
			Topology::AtomCollection	  getAtoms( const Topology::System & p_system ) const;
			Topology::ResidueCollection	  getResidues( const Topology::System & p_system ) const;
			Topology::ChainCollection	  getChains( const Topology::System & p_system ) const;
			Topology::CategoryCollection  getCategories( const Topology::System & p_system ) const;
			bool						  isEmpty( const Topology::System & p_system ) const;
			void						  show() const;
			void						  hide() const;
			void						  extend( float p_distance ) const;
			void						  extendToResidue() const;
			void						  extendToMolecule() const;
			void						  invert() const;
			void						  setRepresentation( const std::string & p_name ) const;
			void						  setRepresentation( const Preset::RepresentationHandle & p_preset ) const;
			void						  setColorScheme(
				App::System::E_COLOR_SCHEME			p_scheme,
				std::optional<Renderer::ColorIndex>	p_colorIndex
			) const;
			void setPropertyColorScheme(
				const std::string &			  p_property,
				Util::Color::E_GRADIENT		  p_gradient,
				SystemItem					  p_scope,
				App::System::E_GRADIENT_SCALE p_scale
			) const;
		};

		const App::System::Selection & _getSelection( const Topology::System & p_system )
		{
			if ( not REG().all_of<Core::Struct::Topology, App::System::Selection>( p_system.entity ) )
			{
				throw pybind11::value_error( "Invalid system." );
			}

			return REG().get<App::System::Selection>( p_system.entity );
		}

		std::vector<Topology::System> SelectionView::getSystems() const
		{
			std::vector<Topology::System> systems;

			REG().view<Core::Struct::Topology, App::System::Selection>().each(
				[ &systems ](
					const Entity p_ent, const Core::Struct::Topology &, const App::System::Selection & p_selection
				)
				{
					if ( p_selection.atoms.any() )
					{
						systems.push_back( Topology::System { p_ent } );
					}
				}
			);

			return systems;
		}

		Topology::AtomCollection SelectionView::getAtoms( const Topology::System & p_system ) const
		{
			const App::System::Selection & selection = _getSelection( p_system );
			return { p_system.entity, selection.atoms.toRangeList<Index>() };
		}

		template<typename Collection, typename AtomToIndex>
		Collection _collectFromSelectedAtoms( const Topology::System & p_system, const AtomToIndex & p_atomToIndex )
		{
			const App::System::Selection & selection = _getSelection( p_system );
			const Core::Struct::Topology & topology	 = REG().get<Core::Struct::Topology>( p_system.entity );
			Topology::RangeList			   indices;

			for ( const Index atom : selection.atoms.toRangeList<Index>() )
			{
				indices.addValue( p_atomToIndex( topology, atom ) );
			}

			return { p_system.entity, indices };
		}

		Topology::ResidueCollection SelectionView::getResidues( const Topology::System & p_system ) const
		{
			return _collectFromSelectedAtoms<Topology::ResidueCollection>(
				p_system,
				[]( const Core::Struct::Topology & p_topology, const Index p_atom )
				{ return p_topology.getAtomResidueIndex( p_atom ); }
			);
		}

		Topology::ChainCollection SelectionView::getChains( const Topology::System & p_system ) const
		{
			return _collectFromSelectedAtoms<Topology::ChainCollection>(
				p_system,
				[]( const Core::Struct::Topology & p_topology, const Index p_atom )
				{ return p_topology.getAtomChainIndex( p_atom ); }
			);
		}

		Topology::CategoryCollection SelectionView::getCategories( const Topology::System & p_system ) const
		{
			return _collectFromSelectedAtoms<Topology::CategoryCollection>(
				p_system,
				[]( const Core::Struct::Topology & p_topology, const Index p_atom )
				{
					return static_cast<Index>(
						toUnderlying( p_topology.getResidueCategory( p_topology.getAtomResidueIndex( p_atom ) ) )
					);
				}
			);
		}

		bool SelectionView::isEmpty( const Topology::System & p_system ) const
		{ return _getSelection( p_system ).atoms.none(); }

		void SelectionView::show() const { executeAction<App::Action::Visibility::SetVisibleSelected>( true ); }

		void SelectionView::hide() const { executeAction<App::Action::Visibility::SetVisibleSelected>( false ); }

		void SelectionView::extend( const float p_distance ) const
		{
			if ( not std::isfinite( p_distance ) )
			{
				throw pybind11::value_error( "Distance must be finite." );
			}
			if ( p_distance < 0.f )
			{
				throw pybind11::value_error( "Distance must not be negative." );
			}
			executeAction<App::Action::Selection::ExtendSelection>( p_distance );
		}

		void SelectionView::extendToResidue() const
		{ executeAction<App::Action::Selection::ExtendSelectionToResidue>(); }

		void SelectionView::extendToMolecule() const
		{ executeAction<App::Action::Selection::ExtendSelectionToMolecule>(); }

		void SelectionView::invert() const { executeAction<App::Action::Selection::InvertSelection>(); }

		void SelectionView::setRepresentation( const std::string & p_name ) const
		{
			THREAD().synchronize(
				[ &p_name ]()
				{
					Preset::executePresetAction<App::Action::Representation::AddSelected>(
						Topology::getRepresentationPreset( p_name )
					);
				}
			);
		}

		void SelectionView::setRepresentation( const Preset::RepresentationHandle & p_preset ) const
		{ Preset::executePresetAction<App::Action::Representation::AddSelected>( p_preset ); }

		void SelectionView::setColorScheme(
			const App::System::E_COLOR_SCHEME		  p_scheme,
			const std::optional<Renderer::ColorIndex> p_colorIndex
		) const
		{
			Topology::validateColorScheme( p_scheme, p_colorIndex );
			if ( p_colorIndex )
			{
				executeAction<App::Action::Color::AddSelected>( p_scheme, *p_colorIndex );
			}
			else
			{
				executeAction<App::Action::Color::AddSelected>( p_scheme );
			}
		}

		void SelectionView::setPropertyColorScheme(
			const std::string &					p_property,
			const Util::Color::E_GRADIENT		p_gradient,
			const SystemItem					p_scope,
			const App::System::E_GRADIENT_SCALE	p_scale
		) const
		{
			Topology::validatePropertyScope( p_scope );
			executeAction<App::Action::Color::AddSelected>( App::System::PropertyColor {
				p_property, p_scope, p_gradient, p_scale } );
		}
	} // namespace

	void SelectionBinder::bind( Module & p_vtxModule )
	{
		const pybind11::module_ & module = p_vtxModule.pyModule();

		VTX::PythonBinding::Helper::declareEnum<App::System::E_SELECTION_STATE>(
			module, "SELECTION_STATE", "Selection state of an item."
		);

		pybind11::class_<SelectionView>(
			module, "Selection", "Current selection, available as vtx.selection.", pybind11::module_local()
		)
			.def( "getSystems", synchronized( &SelectionView::getSystems ), "Return the systems with a selection." )
			.def(
				"getAtoms",
				synchronized( &SelectionView::getAtoms ),
				"Return the selected atoms of a system.",
				pybind11::arg( "system" )
			)
			.def(
				"getResidues",
				synchronized( &SelectionView::getResidues ),
				"Return the residues with at least one selected atom.",
				pybind11::arg( "system" )
			)
			.def(
				"getChains",
				synchronized( &SelectionView::getChains ),
				"Return the chains with at least one selected atom.",
				pybind11::arg( "system" )
			)
			.def(
				"getCategories",
				synchronized( &SelectionView::getCategories ),
				"Return the categories with at least one selected atom.",
				pybind11::arg( "system" )
			)
			.def(
				"isEmpty",
				synchronized( &SelectionView::isEmpty ),
				"Whether nothing is selected in a system.",
				pybind11::arg( "system" )
			)
			.def( "show", &SelectionView::show, "Show the selection." )
			.def( "hide", &SelectionView::hide, "Hide the selection." )
			.def(
				"extend",
				&SelectionView::extend,
				"Add to the selection all visible atoms within the given distance (angstrom) of a selected atom. "
				"For a positive distance, hidden selected atoms are unselected first and only visible selected atoms "
				"are used as seeds. Does nothing if the distance is zero. Raises ValueError if the distance is "
				"negative or not finite.",
				pybind11::arg( "distance" )
			)
			.def(
				"extendToResidue",
				&SelectionView::extendToResidue,
				"Add to the selection all visible atoms of the residues containing a selected atom. Hidden selected "
				"atoms are unselected first and only visible selected atoms are used as seeds."
			)
			.def(
				"extendToMolecule",
				&SelectionView::extendToMolecule,
				"Add to the selection all visible atoms of the molecules containing a selected atom. Hidden selected "
				"atoms are unselected first and only visible selected atoms are used as seeds."
			)
			.def(
				"invert",
				&SelectionView::invert,
				"Invert the selection among visible atoms. Hidden atoms end up unselected."
			)
			.def(
				"setRepresentation",
				pybind11::overload_cast<const std::string &>( &SelectionView::setRepresentation, pybind11::const_ ),
				"Apply a representation preset by name to the selection.",
				pybind11::arg( "name" )
			)
			.def(
				"setRepresentation",
				pybind11::overload_cast<const Preset::RepresentationHandle &>(
					&SelectionView::setRepresentation, pybind11::const_
				),
				"Apply a representation preset to the selection.",
				pybind11::arg( "preset" )
			)
			.def(
				"setColorScheme",
				&SelectionView::setColorScheme,
				"Set the color scheme of the selection. A color index is required for custom schemes.",
				pybind11::arg( "scheme" ),
				pybind11::arg( "colorIndex" ) = pybind11::none()
			)
			.def(
				"setPropertyColorScheme",
				&SelectionView::setPropertyColorScheme,
				"Color the selection by a numeric property with a gradient. Systems without the property are skipped.",
				pybind11::arg( "property" ),
				pybind11::arg( "gradient" ),
				pybind11::arg( "scope" ) = SystemItem::ATOM,
				pybind11::arg( "scale" ) = App::System::E_GRADIENT_SCALE::LINEAR
			);
		module.attr( "selection" ) = SelectionView {};

		p_vtxModule.bindAction<App::Action::Selection::SelectAll>(
			"selectAll", "Select all visible atoms of all systems."
		);
		p_vtxModule.bindAction<App::Action::Selection::Clear>(
			"clearSelection", "Clear the selection of all systems."
		);
	}
} // namespace VTX::App::PythonBinding
