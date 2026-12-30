#include "app/pass/system_updater.hpp"
#include "app/events.hpp"
#include "app/helper/aabb.hpp"
#include "app/helper/source.hpp"
#include "app/helper/system.hpp"
#include "app/helper/trajectory.hpp"
#include "app/preset/color_layout.hpp"
#include "app/preset/representation.hpp"
#include "app/services.hpp"
#include "app/system/color.hpp"
#include "app/system/representation.hpp"
#include "app/system/selection.hpp"
#include "app/system/uid.hpp"
#include "app/system/visibility.hpp"
#include <algorithm>
#include <cassert>
#include <cctype>
#include <core/chemdb/atom.hpp>
#include <core/chemdb/residue.hpp>
#include <core/chemdb/secondary_structure.hpp>
#include <core/struct/molecule.hpp>
#include <core/struct/property.hpp>
#include <optional>
#include <renderer/color.hpp>
#include <renderer/renderer.hpp>
#include <string>
#include <type_traits>
#include <util/constants.hpp>
#include <util/math.hpp>
#include <util/math/transform.hpp>
#include <variant>

namespace VTX::App::Pass
{
	/**
	 * @brief Build data from source to renderer.
	 */
	namespace
	{
		using Renderer::ColorIndex;
		using Renderer::PaletteIndex;

		ColorIndex _colorIndex( const Core::ChemDB::Atom::SYMBOL p_symbol )
		{ return static_cast<int>( p_symbol ) + Preset::LAYOUT_OFFSET_ATOMS; }

		ColorIndex _colorIndex( const Core::ChemDB::Residue::SYMBOL p_symbol )
		{ return static_cast<int>( p_symbol ) + Preset::LAYOUT_OFFSET_RESIDUES; }

		ColorIndex _colorIndex( const Core::ChemDB::SecondaryStructure::TYPE p_type )
		{ return static_cast<int>( p_type ) + Preset::LAYOUT_OFFSET_RIBBONS; }

		ColorIndex _colorIndex( const std::string & p_chainId, const bool p_isHetAtm = false )
		{
			if ( p_chainId.empty() )
			{
				return static_cast<char>( Preset::E_LAYOUT_COLOR_INDEX::CHAIN_UNKNOWM );
			}

			// chain id should be defined by one char
			const char c = static_cast<char>( std::toupper( static_cast<unsigned char>( p_chainId[ 0 ] ) ) );

			const int id = static_cast<int>( c ) - 65; // 65 is A
			if ( id < 0 || id > 26 )
			{
				return static_cast<char>( Preset::E_LAYOUT_COLOR_INDEX::CHAIN_UNKNOWM );
			}

			return p_isHetAtm ? id + Preset::LAYOUT_OFFSET_CHAINS + 1 + 26 : id + Preset::LAYOUT_OFFSET_CHAINS + 1;
		}

		ColorIndex _carbonChainColorIndex( const Core::ChemDB::Atom::SYMBOL p_symbol, const std::string & p_chainId )
		{
			using Core::ChemDB::Atom::SYMBOL;

			return p_symbol == SYMBOL::A_C ? _colorIndex( p_chainId ) : _colorIndex( p_symbol );
		}

		ColorIndex _carbonCustomColorIndex( const Core::ChemDB::Atom::SYMBOL p_symbol, const ColorIndex p_colorIndex )
		{
			using Core::ChemDB::Atom::SYMBOL;

			return p_symbol == SYMBOL::A_C ? p_colorIndex : _colorIndex( p_symbol );
		}

		constexpr PaletteIndex _paletteIndex( const Util::Color::E_GRADIENT p_gradient, const ColorIndex p_entry )
		{
			return static_cast<PaletteIndex>(
				( 1 + static_cast<size_t>( p_gradient ) ) * Renderer::Color::PAGE_SIZE + p_entry
			);
		}

		class AtomIndexToMoleculeIndex
		{
		  public:
			AtomIndexToMoleculeIndex( const Core::Struct::Molecules & p_mols ) : _mols( p_mols ) {}

			size_t operator()( const Index p_atom )
			{
				for ( size_t it_molIdx = 0; it_molIdx < _mols.get().molecules.size(); it_molIdx++ )
				{
					const auto & mol = _mols.get().molecules[ it_molIdx ];
					if ( mol.contains( p_atom ) )
					{
						return static_cast<size_t>( it_molIdx );
					}
				}
				return TypeMax<size_t>;
			}

		  private:
			std::reference_wrapper<const Core::Struct::Molecules> _mols;
		};

		size_t _applyPropertyColors(
			const std::span<Renderer::PaletteIndex> p_atoms,
			const Core::Struct::Topology &			p_topology,
			const System::Color &					p_color,
			const Core::Struct::Property * const	p_properties,
			const Core::Struct::Molecules &			p_molecules
		)
		{
			const Renderer::PaletteIndex unknown
				= static_cast<Renderer::PaletteIndex>( Preset::E_LAYOUT_COLOR_INDEX::ATOM_UNKNOWN );
			size_t count = 0;

			for ( const auto & entry : p_color.propertyColorAtoms )
			{
				const System::PropertyColor &		 propertyColor = entry.first;
				const Core::Struct::IndexRangeList & ranges		   = entry.second;
				std::function<size_t( const Index )> atomIndexToPropertyIndex
					= []( const Index p_atom ) { return static_cast<size_t>( p_atom ); };
				switch ( entry.first.scope )
				{
				case Core::Struct::E_SYSTEM_ITEM::ATOM: break;
				case Core::Struct::E_SYSTEM_ITEM::RESIDUE:
					atomIndexToPropertyIndex = [ & ]( const Index p_atom )
					{ return static_cast<size_t>( p_topology.atomResidueIndexes[ p_atom ] ); };
					break;
				case Core::Struct::E_SYSTEM_ITEM::MOLECULE:
					if ( not p_molecules.noBonds )
					{
						atomIndexToPropertyIndex = AtomIndexToMoleculeIndex( p_molecules );
					}
					break;
				default: break;
				}

				assert(
					propertyColor.scope == Core::Struct::E_SYSTEM_ITEM::RESIDUE
					|| propertyColor.scope == Core::Struct::E_SYSTEM_ITEM::ATOM
					|| propertyColor.scope == Core::Struct::E_SYSTEM_ITEM::MOLECULE
				);

				count += ranges.count();
				for ( const Index atom : ranges )
				{
					p_atoms[ atom ] = unknown;
				}

				if ( not p_properties )
				{
					continue;
				}
				const std::unordered_map<std::string, Core::Struct::PropertyValues> & propertyValues
					= Core::Struct::selectProperty( propertyColor.scope, *p_properties );
				const auto it = propertyValues.find( propertyColor.property );
				if ( it == propertyValues.end() )
				{
					continue;
				}

				std::visit(
					[ & ]( const auto & p_values )
					{
						using T = typename std::decay_t<decltype( p_values )>::value_type;

						if constexpr ( std::is_arithmetic_v<T> )
						{
							const auto getValue = [ & ]( const Index p_atom ) -> std::optional<double>
							{
								const size_t index = atomIndexToPropertyIndex( p_atom );
								if ( index >= p_values.size() )
								{
									return std::nullopt;
								}

								const double value = static_cast<double>( p_values[ index ] );
								if ( Util::Math::isnan( value ) || Util::Math::isinf( value ) )
								{
									return std::nullopt;
								}

								if ( propertyColor.scale == System::E_GRADIENT_SCALE::LOG )
								{
									if ( value <= 0. )
									{
										return std::nullopt;
									}

									return Util::Math::log( value );
								}

								return value;
							};

							double min = TypeMax<double>;
							double max = TypeLowest<double>;
							for ( const Index atom : ranges )
							{
								const std::optional<double> value = getValue( atom );
								if ( value )
								{
									min = std::min( min, *value );
									max = std::max( max, *value );
								}
							}

							const double halfExtent = 0.5 * max - 0.5 * min;
							for ( const Index atom : ranges )
							{
								const std::optional<double> value = getValue( atom );
								if ( not value )
								{
									continue;
								}

								const double t = halfExtent > 0. ? ( 0.5 * *value - 0.5 * min ) / halfExtent : 0.5;
								const Renderer::ColorIndex color = static_cast<Renderer::ColorIndex>(
									Util::Math::round( t * static_cast<double>( Preset::COLOR_LAYOUT_SIZE - 1 ) )
								);
								p_atoms[ atom ] = _paletteIndex( propertyColor.gradient, color );
							}
						}
					},
					it->second
				);
			}

			return count;
		}
	} // namespace

	SystemUpdater::SystemUpdater()
	{
		auto & reg = REG();
		auto & hub = HUB();

		// System.
		_systemLoadConnection = hub.connect<Events::SystemLoad, &SystemUpdater::_onSystemLoad>( this );
		_trajectoryFrameChangedConnection
			= hub.connect<Events::TrajectoryCurrentFrameChange, &SystemUpdater::_onTrajectoryCurrentFrameChange>(
				this
			);
		_topologyUpdatedConnection
			= reg.on_update<Core::Struct::Topology>().connect<&SystemUpdater::_onUpdateTopology>( this );
		_transformUpdatedConnection
			= reg.on_update<Util::Math::Transform>().connect<&SystemUpdater::_onUpdateTransform>( this );
		_visibilityUpdatedConnection
			= reg.on_update<App::System::Visibility>().connect<&SystemUpdater::_onUpdateVisibility>( this );
		_selectionUpdatedConnection
			= reg.on_update<App::System::Selection>().connect<&SystemUpdater::_onUpdateSelection>( this );
		_representationUpdatedConnection
			= reg.on_update<App::System::Representation>().connect<&SystemUpdater::_onUpdateRepresentation>( this );
		_colorUpdatedConnection = reg.on_update<App::System::Color>().connect<&SystemUpdater::_onUpdateColor>( this );
		_propertyConstructedConnection
			= reg.on_construct<Core::Struct::Property>().connect<&SystemUpdater::_onUpdateProperty>( this );
		_propertyUpdatedConnection
			= reg.on_update<Core::Struct::Property>().connect<&SystemUpdater::_onUpdateProperty>( this );
		_systemDestroyedConnection
			= reg.on_destroy<Core::Struct::Topology>().connect<&SystemUpdater::_onDestroySystem>( this );

		// Representation preset.
		_representationPresetConstructedConnection
			= reg.on_construct<App::Preset::Representation>().connect<&SystemUpdater::_onUpdateRepresentationPreset>(
				this
			);
		_representationPresetUpdatedConnection
			= reg.on_update<App::Preset::Representation>().connect<&SystemUpdater::_onUpdateRepresentationPreset>(
				this
			);
		_representationPresetDestroyedConnection
			= reg.on_destroy<App::Preset::Representation>().connect<&SystemUpdater::_onDestroyRepresentationPreset>(
				this
			);

		RENDERER().setSystemSource( *this );
	}

	SystemUpdater::~SystemUpdater()
	{
		if ( ECS::hasCtx<Renderer::Renderer>() )
		{
			RENDERER().unsetSystemSource();
		}
	}

	const Core::Struct::Topology & SystemUpdater::topology( const Renderer::Source::Key p_system ) const
	{ return REG().get<Core::Struct::Topology>( Helper::Source::toEntity( p_system ) ); }

	Util::Math::Range<UID32> SystemUpdater::atomUids( const Renderer::Source::Key p_system ) const
	{ return REG().get<App::System::UID>( Helper::Source::toEntity( p_system ) ).atoms; }

	Util::Math::Range<UID32> SystemUpdater::residueUids( const Renderer::Source::Key p_system ) const
	{ return REG().get<App::System::UID>( Helper::Source::toEntity( p_system ) ).residues; }

	const Util::Math::BitSet & SystemUpdater::visibility( const Renderer::Source::Key p_system ) const
	{ return REG().get<App::System::Visibility>( Helper::Source::toEntity( p_system ) ).atoms; }

	const Util::Math::BitSet & SystemUpdater::selection( const Renderer::Source::Key p_system ) const
	{ return REG().get<App::System::Selection>( Helper::Source::toEntity( p_system ) ).atoms; }

	void SystemUpdater::visitPositions( const Renderer::Source::Key p_system, const PositionVisitor & p_visitor ) const
	{ Helper::Trajectory::visitCurrentFrame( Helper::Source::toEntity( p_system ), p_visitor ); }

	void SystemUpdater::forEachRepresentationRange(
		const Renderer::Source::Key	  p_system,
		const RepresentationVisitor & p_visitor
	) const
	{
		const App::System::Representation & representation
			= REG().get<App::System::Representation>( Helper::Source::toEntity( p_system ) );
		for ( const auto & [ preset, ranges ] : representation.presetAtoms )
		{
			p_visitor( Helper::Source::toKey( preset ), ranges );
		}
	}

	void SystemUpdater::fillAtomColors(
		const Renderer::Source::Key				p_system,
		const std::span<Renderer::PaletteIndex> p_colors
	) const
	{
		const Entity					entity	  = Helper::Source::toEntity( p_system );
		const Core::Struct::Topology &	data	  = REG().get<Core::Struct::Topology>( entity );
		const Core::Struct::Molecules & molecules = REG().get<Core::Struct::Molecules>( entity );
		const App::System::Color &		color	  = REG().get<App::System::Color>( entity );
		[[maybe_unused]] size_t			count	  = 0;

		assert( p_colors.size() == data.getAtomCount() );

		for ( const auto & [ scheme, ranges ] : color.colorSchemeAtoms )
		{
			if ( scheme == App::System::E_COLOR_SCHEME::ATOM )
			{
				for ( const Index atom : ranges )
				{
					p_colors[ atom ] = _colorIndex( data.getAtomSymbol( atom ) );
				}
			}
			else if ( scheme == App::System::E_COLOR_SCHEME::CARBON_CHAIN )
			{
				for ( const Index atom : ranges )
				{
					const Index chain = data.getAtomChainIndex( atom );
					p_colors[ atom ] = _carbonChainColorIndex( data.getAtomSymbol( atom ), data.getChainName( chain ) );
				}
			}
			else if ( scheme == App::System::E_COLOR_SCHEME::RESIDUE )
			{
				for ( const Index atom : ranges )
				{
					const Index residue = data.atomResidueIndexes[ atom ];
					p_colors[ atom ]	= _colorIndex( data.getResidueSymbol( residue ) );
				}
			}
			else if ( scheme == App::System::E_COLOR_SCHEME::CHAIN )
			{
				for ( const Index atom : ranges )
				{
					const Index chain = data.getAtomChainIndex( atom );
					p_colors[ atom ]  = _colorIndex( data.getChainName( chain ) );
				}
			}
			else
			{
				assert( false && "Unsupported renderer atom color scheme." );
			}

			count += ranges.count();
		}
		for ( const auto & [ colorIndex, ranges ] : color.customColorAtoms )
		{
			for ( const Index atom : ranges )
			{
				p_colors[ atom ] = colorIndex;
			}
			count += ranges.count();
		}
		for ( const auto & [ colorIndex, ranges ] : color.carbonCustomColorAtoms )
		{
			for ( const Index atom : ranges )
			{
				p_colors[ atom ] = _carbonCustomColorIndex( data.getAtomSymbol( atom ), colorIndex );
			}
			count += ranges.count();
		}
		count += _applyPropertyColors(
			p_colors, data, color, REG().try_get<Core::Struct::Property>( entity ), molecules
		);

		assert( count == data.getAtomCount() );
	}

	void SystemUpdater::fillResidueColors(
		const Renderer::Source::Key				p_system,
		const std::span<Renderer::PaletteIndex> p_colors
	) const
	{
		const Entity				   entity	= Helper::Source::toEntity( p_system );
		const Core::Struct::Topology & topology = REG().get<Core::Struct::Topology>( entity );
		const App::System::Color &	   color	= REG().get<App::System::Color>( entity );
		[[maybe_unused]] size_t		   count	= 0;

		assert( p_colors.size() == topology.getResidueCount() );

		for ( const auto & [ scheme, ranges ] : color.colorSchemeSecondaryStructureResidues )
		{
			if ( scheme == App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE::STRUCTURE )
			{
				for ( const Index residue : ranges )
				{
					p_colors[ residue ] = _colorIndex( topology.getResidueSecondaryStructureType( residue ) );
				}
			}
			else if ( scheme == App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE::CHAIN )
			{
				for ( const Index residue : ranges )
				{
					const Index chain	= topology.getResidueChainIndex( residue );
					p_colors[ residue ] = _colorIndex( topology.getChainName( chain ) );
				}
			}
			else if ( scheme == App::System::E_COLOR_SCHEME_SECONDARY_STRUCTURE::RESIDUE )
			{
				for ( const Index residue : ranges )
				{
					p_colors[ residue ] = _colorIndex( topology.getResidueSymbol( residue ) );
				}
			}
			else
			{
				assert( false && "Unsupported secondary structure color scheme." );
			}

			count += ranges.count();
		}
		for ( const auto & [ colorIndex, ranges ] : color.customSecondaryStructureColorResidues )
		{
			for ( const Index residue : ranges )
			{
				p_colors[ residue ] = colorIndex;
			}
			count += ranges.count();
		}

		assert( count == topology.getResidueCount() );
	}

	void SystemUpdater::_onSystemLoad( const Events::SystemLoad & p_event )
	{
		Helper::AABB::invalidateScene();

		const auto & transform = REG().get<Util::Math::Transform>( p_event.system );
		RENDERER().addSystem( Helper::Source::toKey( p_event.system ), transform.computeMatrix() );
	}

	void SystemUpdater::_onDestroySystem( Registry &, const Entity p_e )
	{ RENDERER().removeSystem( Helper::Source::toKey( p_e ) ); }

	void SystemUpdater::_onUpdateTransform( Registry & p_r, Entity p_e )
	{
		// Filter entities that are not systems (can be optimized with custom event).
		if ( not p_r.all_of<Core::Struct::Topology>( p_e ) )
		{
			return;
		}

		const auto & transform = p_r.get<Util::Math::Transform>( p_e );
		RENDERER().setSystemTransform( Helper::Source::toKey( p_e ), transform.computeMatrix() );
	}

	void SystemUpdater::_onUpdateTopology( Registry &, Entity p_e )
	{ RENDERER().setSystemDirty( Helper::Source::toKey( p_e ), Renderer::Source::E_SYSTEM_DIRTY::STRUCTURE ); }

	void SystemUpdater::_onTrajectoryCurrentFrameChange( const Events::TrajectoryCurrentFrameChange & p_event )
	{
		Helper::AABB::invalidate( p_event.system );
		Helper::System::invalidateAtomGrid( p_event.system );
		RENDERER().setSystemDirty(
			Helper::Source::toKey( p_event.system ), Renderer::Source::E_SYSTEM_DIRTY::TRAJECTORY
		);
	}

	void SystemUpdater::_onUpdateVisibility( Registry &, Entity p_e )
	{ RENDERER().setSystemDirty( Helper::Source::toKey( p_e ), Renderer::Source::E_SYSTEM_DIRTY::VISIBILITY ); }

	void SystemUpdater::_onUpdateSelection( Registry &, Entity p_e )
	{ RENDERER().setSystemDirty( Helper::Source::toKey( p_e ), Renderer::Source::E_SYSTEM_DIRTY::SELECTION ); }

	void SystemUpdater::_onUpdateRepresentation( Registry &, Entity p_e )
	{ RENDERER().setSystemDirty( Helper::Source::toKey( p_e ), Renderer::Source::E_SYSTEM_DIRTY::REPRESENTATION ); }

	void SystemUpdater::_onUpdateColor( Registry &, Entity p_e )
	{ RENDERER().setSystemDirty( Helper::Source::toKey( p_e ), Renderer::Source::E_SYSTEM_DIRTY::COLOR ); }

	void SystemUpdater::_onUpdateProperty( Registry & p_r, Entity p_e )
	{
		const App::System::Color * const color = p_r.try_get<App::System::Color>( p_e );
		if ( color == nullptr || color->propertyColorAtoms.empty() )
		{
			return;
		}

		RENDERER().setSystemDirty( Helper::Source::toKey( p_e ), Renderer::Source::E_SYSTEM_DIRTY::COLOR );
	}

	void SystemUpdater::_onUpdateRepresentationPreset( Registry & p_r, const Entity p_e )
	{ RENDERER().setRepresentation( Helper::Source::toKey( p_e ), p_r.get<App::Preset::Representation>( p_e ) ); }

	void SystemUpdater::_onDestroyRepresentationPreset( Registry &, const Entity p_e )
	{ RENDERER().removeRepresentation( Helper::Source::toKey( p_e ) ); }
} // namespace VTX::App::Pass
