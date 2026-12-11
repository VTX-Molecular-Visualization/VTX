#include "io/reader.hpp"
#include "io/util/bond_order_guessing.hpp"
#include "io/util/bond_recomputation.hpp"
#include "io/util/secondary_structure.hpp"
#include <algorithm>
#include <cassert>
#include <core/chemdb/atom.hpp>
#include <core/chemdb/bond.hpp>
#include <core/chemdb/category.hpp>
#include <core/chemdb/residue.hpp>
#include <core/chemdb/secondary_structure.hpp>
#include <optional>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <util/chrono.hpp>
#include <util/exceptions.hpp>
#include <util/logger.hpp>
#include <utility>

#ifdef _MSC_VER
#pragma warning( push, 0 )
#endif
#include <chemfiles.hpp>
#ifdef _MSC_VER
#pragma warning( pop )
#endif

namespace VTX::IO
{
	using namespace VTX::Core::ChemDB;
	using namespace VTX::Core::Struct;
	using namespace VTX::Util;
	using VTX::Util::Thread::StopToken;

	namespace
	{
		using NameIdMap = std::unordered_map<std::string, uint>;

		void _computeSpatialData(
			const std::span<const Vec3f>   p_positions,
			VTX::Util::Math::AABB &		   p_aabb,
			VTX::Util::Math::Grid<Index> & p_atomGrid
		)
		{
			p_aabb	   = {};
			p_atomGrid = {};

			for ( Index atomIndex = 0; atomIndex < static_cast<Index>( p_positions.size() ); ++atomIndex )
			{
				const Vec3f & position = p_positions[ atomIndex ];
				p_aabb.extend( position, Core::ChemDB::Atom::VDW_RADIUS_MIN );
				p_atomGrid.add( atomIndex, position );
			}
		}
	} // namespace

	struct SystemReader::Impl
	{
		FilePath								_filePath;
		READER_OPTION							_readerOption;
		StopToken								_stopToken;
		std::optional<std::string>				_buffer; // kept alive for memory_reader
		chemfiles::Trajectory					_trajectory;
		chemfiles::Frame						_currentFrame;
		chemfiles::Topology						_topology;
		const std::vector<chemfiles::Residue> * _residues		  = nullptr;
		const std::vector<chemfiles::Bond> *	_bonds			  = nullptr;
		const chemfiles::Residue *				_currentResidue	  = nullptr;
		const chemfiles::Atom *					_currentAtom	  = nullptr;
		int64_t									_currentAtomIndex = -1;
		int64_t									_currentFrameIdx  = -1;
		std::vector<Index>						_atomOriginalIndexes;
		Frame									_firstFrame;
		bool									_hasSecondaryStructureData = false;

		Impl( const FilePath & p_path, const READER_OPTION p_options, StopToken p_stopToken ) :
			_filePath( p_path ), _readerOption( p_options ), _stopToken( std::move( p_stopToken ) ),
			_trajectory( chemfiles::Trajectory( p_path.string(), 'r' ) )
		{ _init(); }

		Impl(
			MemoryBuffer &&		p_buffer,
			const FilePath &	p_path,
			const READER_OPTION p_options,
			StopToken			p_stopToken
		) :
			_filePath( p_path ), _readerOption( p_options ), _stopToken( std::move( p_stopToken ) ),
			_buffer( std::move( p_buffer ) ), _trajectory(
												  chemfiles::Trajectory::memory_reader(
													  _buffer->c_str(),
													  _buffer->size(),
													  chemfiles::guess_format( p_path.string() )
												  )
											  )
		{ _init(); }

		size_t frameCount() const { return _trajectory.size(); }

		void get(
			const Category::Dictionary &   p_categories,
			Topology &					   p_topology,
			Metadata &					   p_metadata,
			VTX::Util::Math::AABB &		   p_aabb,
			VTX::Util::Math::Grid<Index> & p_atomGrid,
			Molecules &					   p_molecule
		)
		{
			const ScopedChrono chrono( "SystemReader::Impl::get" );
			VTX_INFO( "Reading topology" );

			if ( _stopToken.stop_requested() )
			{
				return;
			}

			// Metadata.
			_atomOriginalIndexes.clear();
			p_metadata.path			= _filePath;
			p_metadata.readerOption = _readerOption;
			p_metadata.pdbIDCode	= _currentFrame.get( "pdb_idcode" ) ? _currentFrame.get( "pdb_idcode" )->as_string()
																		: PDB_ID_CODE_DEFAULT;
			p_metadata.name			= _currentFrame.get( "name" ) ? _currentFrame.get( "name" )->as_string() : "";
			p_metadata.topologyState   = TOPOLOGY_STATE::OK;
			_hasSecondaryStructureData = false;

			// Strip leading dot from extension (e.g. ".pdb" -> "pdb")
			std::string ext = _filePath.extension().string();
			ext				= ext.starts_with( '.' ) ? ext.substr( 1 ) : ext;

			// No residues, rebuild topology with an artificial residue.
			if ( _residues->empty() )
			{
				p_metadata.topologyState |= TOPOLOGY_STATE::MISSING_RESIDUES;
				VTX_WARNING( "No residues found" );
				_retopologize( p_categories, p_topology, p_molecule, p_metadata, p_aabb, p_atomGrid );
				return;
			}

			Index currentChainIndex		   = INVALID_INDEX;
			Index currentChainResidueCount = 0;
			Index expectedNextAtomIndex	   = 0;
			Index coveredAtomCount		   = 0;

			std::unordered_set<std::string> seenChainNames;
			std::string						previousChainName;

			Category::TYPE lastCategoryEnum = Category::TYPE::UNKNOWN;

			const Index residueCount = static_cast<Index>( _residues->size() );
			p_topology.initResidues( residueCount );
			p_topology.initAtoms( static_cast<Index>( _currentFrame.size() ) );

			NameIdMap residueNameIdMap { { "", 0 } };
			NameIdMap atomNameIdMap { { "", 0 } };

			for ( Index residueIdx = 0; residueIdx < residueCount; ++residueIdx )
			{
				if ( _stopToken.stop_requested() )
				{
					return;
				}

				_currentResidue = &( ( *_residues )[ residueIdx ] );

				std::string		  chainName		 = _residueStringProp( "chainname" );
				const std::string residueName	 = _currentResidue->name();
				const bool		  isEmptyResidue = _currentResidue->size() == 0;
				Index residueFirstAtomIndex		 = isEmptyResidue ? static_cast<Index>( _currentFrame.size() )
																  : static_cast<Index>( *_currentResidue->begin() );
				coveredAtomCount += static_cast<Index>( _currentResidue->size() );

				if ( residueIdx > 0 && chainName != previousChainName && seenChainNames.contains( chainName ) )
				{
					VTX_WARNING( "Chain '{}' is used for not contiguous multiple chains", chainName );
					p_metadata.topologyState |= TOPOLOGY_STATE::CHAIN_DEGENERATED;
					break;
				}

				const Category::TYPE categoryEnum = _findCategoryType( ext, residueName );

				const bool createNewChain = p_topology.getChainCount() == 0 || not seenChainNames.contains( chainName )
											|| categoryEnum != lastCategoryEnum;

				if ( createNewChain )
				{
					if ( currentChainIndex != INVALID_INDEX )
					{
						p_topology.chainResidueCounts[ currentChainIndex ] = currentChainResidueCount;
					}

					p_topology.appendNewChain();
					currentChainIndex++;

					p_topology.chainNames[ currentChainIndex ]		   = chainName;
					p_topology.chainFirstResidues[ currentChainIndex ] = residueIdx;

					currentChainResidueCount = 0;

					if ( not seenChainNames.contains( chainName ) )
					{
						seenChainNames.emplace( chainName );
					}
					lastCategoryEnum = categoryEnum;
				}

				previousChainName = chainName;
				currentChainResidueCount++;

				if ( isEmptyResidue )
				{
					VTX_WARNING( "Empty residue found" );
					residueFirstAtomIndex = expectedNextAtomIndex;
				}

				if ( residueFirstAtomIndex != expectedNextAtomIndex )
				{
					VTX_WARNING( "Residues in chain '{}' do not form a contiguous atom range", chainName );
					p_metadata.topologyState |= TOPOLOGY_STATE::CHAIN_ORDER_DEGENERATED;
					break;
				}
				if ( not isEmptyResidue )
				{
					expectedNextAtomIndex = residueFirstAtomIndex + static_cast<Index>( _currentResidue->size() );
				}

				p_topology.residueChainIndexes[ residueIdx ]	 = currentChainIndex;
				p_topology.residueFirstAtomIndexes[ residueIdx ] = residueFirstAtomIndex;
				p_topology.residueAtomCounts[ residueIdx ]		 = static_cast<Index>( _currentResidue->size() );
				_fillResidue( p_categories, residueIdx, residueIdx, p_topology, residueNameIdMap );

				bool  isFirstAtomInResidue = true;
				Index previousAtomIndex	   = INVALID_INDEX;

				for ( const size_t atom : *_currentResidue )
				{
					const Index atomIndex = static_cast<Index>( atom );

					if ( not isFirstAtomInResidue && atomIndex != previousAtomIndex + 1 )
					{
						VTX_WARNING( "Atoms in residue {} are not contiguous", residueIdx );
						p_metadata.topologyState |= TOPOLOGY_STATE::RESIDUE_DEGENERATED;
						break;
					}

					_fillAtom( atomIndex, atomIndex, residueIdx, p_topology, atomNameIdMap );

					previousAtomIndex	 = atomIndex;
					isFirstAtomInResidue = false;
				}

				// Retopo.
				if ( p_metadata.topologyState != TOPOLOGY_STATE::OK )
				{
					break;
				}
			}

			if ( p_metadata.topologyState != TOPOLOGY_STATE::OK )
			{
				_retopologize( p_categories, p_topology, p_molecule, p_metadata, p_aabb, p_atomGrid );
				return;
			}

			if ( coveredAtomCount != static_cast<Index>( _currentFrame.size() ) )
			{
				p_metadata.topologyState |= TOPOLOGY_STATE::ATOM_RESIDUE_MEMBERSHIP;
				VTX_WARNING( "Some atoms are not assigned to any residue" );

				_retopologize( p_categories, p_topology, p_molecule, p_metadata, p_aabb, p_atomGrid );
				return;
			}

			if ( currentChainResidueCount != 0 )
			{
				p_topology.chainResidueCounts[ currentChainIndex ] = currentChainResidueCount;
			}

			_shrinkCategoryResidues( p_topology );
			_fillBonds( p_topology, p_molecule );
			_computeSpatialData( _firstFrame, p_aabb, p_atomGrid );
			_recomputeMissingData( p_topology, _firstFrame, p_atomGrid );
		}

		void get( const FrameIndex & p_frameIndex, VTX::Core::Struct::Frame & p_positions )
		{
			if ( _stopToken.stop_requested() )
			{
				return;
			}

			if ( p_frameIndex == 0 && not _firstFrame.empty() )
			{
				p_positions = std::move( _firstFrame );
				_firstFrame.clear();
				return;
			}

			_currentFrameIdx = p_frameIndex;
			_currentFrame	 = _trajectory.read_at( p_frameIndex );

			if ( _stopToken.stop_requested() )
			{
				return;
			}

			const chemfiles::span<chemfiles::Vector3D> & pos = _currentFrame.positions();
			p_positions.resize( pos.size() );

			// Retopologized.
			if ( not _atomOriginalIndexes.empty() )
			{
				if ( pos.size() != _atomOriginalIndexes.size() )
				{
					throw IOException(
						"Frame {} has {} atoms, {} expected", p_frameIndex, pos.size(), _atomOriginalIndexes.size()
					);
				}

				for ( size_t i = 0; i < pos.size(); ++i )
				{
					const Index sourceAtomIndex = _atomOriginalIndexes[ i ];
					p_positions[ i ]			= _toVec3f( pos[ sourceAtomIndex ] );
				}
			}
			// Normal.
			else
			{
				for ( size_t i = 0; i < pos.size(); ++i )
				{
					p_positions[ i ] = _toVec3f( pos[ i ] );
				}
			}
		}

		void set( const StopToken & p_ ) noexcept { _stopToken = p_; }

		void releaseTopologyData()
		{
			_currentFrame			   = chemfiles::Frame {};
			_topology				   = chemfiles::Topology {};
			_residues				   = nullptr;
			_bonds					   = nullptr;
			_currentResidue			   = nullptr;
			_currentAtom			   = nullptr;
			_currentAtomIndex		   = -1;
			_currentFrameIdx		   = -1;
			_firstFrame				   = Frame {};
			_hasSecondaryStructureData = false;
		}

		void setAtomOriginalIndexes( std::vector<Index> p_atomOriginalIndexes )
		{
			const size_t atomCount = _currentFrame.size();
			if ( p_atomOriginalIndexes.size() != atomCount )
			{
				throw IOException(
					"Atom count mismatch between trajectory ({}) and system ({})",
					atomCount,
					p_atomOriginalIndexes.size()
				);
			}

			_atomOriginalIndexes = std::move( p_atomOriginalIndexes );

			if ( not _firstFrame.empty() )
			{
				_remapFirstFrame();
			}
		}

	  private:
		void _init()
		{
			chemfiles::set_warning_callback( []( const std::string & ) {} );

			if ( _stopToken.stop_requested() )
			{
				return;
			}

			if ( _trajectory.size() == 0 )
			{
				throw IOException( "Trajectory is empty" );
			}

			get( 0, _firstFrame );
			_topology = _currentFrame.topology();
			_residues = &_topology.residues();
			_bonds	  = &_topology.bonds();

			if ( _stopToken.stop_requested() )
			{
				return;
			}

			if ( _currentFrame.size() != _topology.size() )
			{
				throw IOException( "Atom/topology size mismatch" );
			}
		}

		std::string _residueStringProp( const std::string & p_property, const std::string & p_default = "" ) const
		{
			const auto & opt = _currentResidue->properties().get( p_property );
			return opt ? opt.value().as_string() : p_default;
		}

		static Category::TYPE _findCategoryType(
			const std::string & p_ext,
			const std::string & /*p_residueName*/
		)
		{
			if ( p_ext == "pdb" || p_ext == "mmcif" || p_ext == "mmtf" )
			{
				return Category::TYPE::POLYMER;
			}
			return Category::TYPE::POLYMER;
		}

		void _retopologize(
			const Category::Dictionary &   p_categories,
			Topology &					   p_topology,
			Molecules &					   p_molecule,
			Metadata &					   p_metadata,
			VTX::Util::Math::AABB &		   p_aabb,
			VTX::Util::Math::Grid<Index> & p_atomGrid
		)
		{
			const ScopedChrono chrono( "SystemReader::Impl::_retopologize" );
			VTX_INFO( "Retopologizing structure" );

			// Clean previous data.
			p_topology				   = Topology();
			p_molecule				   = Molecules();
			_hasSecondaryStructureData = false;

			// Temporary structures.
			struct Residue
			{
				Index			   sourceResidueIndex = INVALID_INDEX;
				Index			   firstAtomIndex	  = INVALID_INDEX;
				std::vector<Index> atomIndexes;
				bool			   isArtificial = false;
			};

			struct Chain
			{
				std::string		   name;
				std::vector<Index> residueIndexes;
			};

			// Local data.
			std::vector<Chain>					   chains;
			std::vector<Residue>				   residues;
			std::unordered_map<std::string, Index> chainNameToIndex;
			std::vector<Index>					   oldAtomToNewAtom( _currentFrame.size(), INVALID_INDEX );
			std::vector<Index>					   oldResidueToNewResidue( _residues->size(), INVALID_INDEX );
			Topology							   topology;

			chains.reserve( _residues->size() );
			residues.reserve( _residues->size() );

			// Create mapping of data old-new.
			for ( Index sourceResidueIndex = 0; sourceResidueIndex < static_cast<Index>( _residues->size() );
				  ++sourceResidueIndex )
			{
				if ( _stopToken.stop_requested() )
				{
					return;
				}

				_currentResidue = &( ( *_residues )[ sourceResidueIndex ] );

				if ( _currentResidue->size() == 0 )
				{
					VTX_WARNING( "Empty residue found. Skipping residue." );
					continue;
				}

				const std::string chainName = _residueStringProp( "chainname" );

				auto chainIt = chainNameToIndex.find( chainName );
				if ( chainIt == chainNameToIndex.end() )
				{
					const Index chainIndex = static_cast<Index>( chains.size() );
					chainIt				   = chainNameToIndex.emplace( chainName, chainIndex ).first;
					chains.emplace_back( Chain { .name = chainName } );
				}

				Residue residue { .sourceResidueIndex = sourceResidueIndex };
				residue.atomIndexes.reserve( _currentResidue->size() );

				for ( const size_t atom : *_currentResidue )
				{
					const Index atomIndex = static_cast<Index>( atom );
					if ( atomIndex >= static_cast<Index>( _currentFrame.size() ) )
					{
						VTX_WARNING( "Residue {} references invalid atom {}", sourceResidueIndex, atomIndex );
						continue;
					}

					if ( oldAtomToNewAtom[ atomIndex ] != INVALID_INDEX )
					{
						VTX_WARNING( "Atom {} is referenced by multiple residues. Skipping duplicate.", atomIndex );
						continue;
					}

					residue.atomIndexes.emplace_back( atomIndex );
					oldAtomToNewAtom[ atomIndex ] = 0;
				}

				if ( residue.atomIndexes.empty() )
				{
					VTX_WARNING( "Empty residue found. Skipping residue." );
					continue;
				}

				std::ranges::sort( residue.atomIndexes );
				residue.firstAtomIndex = residue.atomIndexes.front();

				const Index residueIndex = static_cast<Index>( residues.size() );
				residues.emplace_back( std::move( residue ) );
				std::vector<Index> & chainResidueIndexes = chains[ chainIt->second ].residueIndexes;
				chainResidueIndexes.emplace_back( residueIndex );
			}

			std::vector<Index> orphanAtomIndexes;
			for ( Index atomIndex = 0; atomIndex < static_cast<Index>( _currentFrame.size() ); ++atomIndex )
			{
				if ( oldAtomToNewAtom[ atomIndex ] == INVALID_INDEX )
				{
					orphanAtomIndexes.emplace_back( atomIndex );
				}
			}

			if ( not orphanAtomIndexes.empty() )
			{
				if ( not _residues->empty() )
				{
					p_metadata.topologyState |= TOPOLOGY_STATE::ATOM_RESIDUE_MEMBERSHIP;
					VTX_WARNING( "Some atoms are not assigned to any residue, wrapping them in an artificial residue" );
				}

				const std::string artificialChainName;
				auto			  chainIt = chainNameToIndex.find( artificialChainName );
				if ( chainIt == chainNameToIndex.end() )
				{
					const Index chainIndex = static_cast<Index>( chains.size() );
					chainIt				   = chainNameToIndex.emplace( artificialChainName, chainIndex ).first;
					chains.emplace_back( Chain { .name = artificialChainName } );
				}

				Residue residue;
				residue.firstAtomIndex	 = orphanAtomIndexes.front();
				residue.atomIndexes		 = std::move( orphanAtomIndexes );
				residue.isArtificial	 = true;
				const Index residueIndex = static_cast<Index>( residues.size() );
				residues.emplace_back( std::move( residue ) );
				chains[ chainIt->second ].residueIndexes.emplace_back( residueIndex );
			}

			std::ranges::fill( oldAtomToNewAtom, INVALID_INDEX );

			for ( Chain & chain : chains )
			{
				std::ranges::sort(
					chain.residueIndexes,
					[ &residues ]( const Index p_lhs, const Index p_rhs )
					{ return residues[ p_lhs ].firstAtomIndex < residues[ p_rhs ].firstAtomIndex; }
				);
			}

			topology.initChains( static_cast<Index>( chains.size() ) );
			topology.initResidues( static_cast<Index>( residues.size() ) );
			topology.initAtoms( static_cast<Index>( _currentFrame.size() ) );
			_atomOriginalIndexes.resize( _currentFrame.size() );

			NameIdMap residueNameIdMap { { "", 0 } };
			NameIdMap atomNameIdMap { { "", 0 } };

			Index targetResidueIndex = 0;
			Index targetAtomIndex	 = 0;

			// Fill contiguous topology.
			for ( Index chainIndex = 0; chainIndex < static_cast<Index>( chains.size() ); ++chainIndex )
			{
				if ( _stopToken.stop_requested() )
				{
					return;
				}

				const Chain & chain = chains[ chainIndex ];

				topology.chainNames[ chainIndex ]		  = chain.name;
				topology.chainFirstResidues[ chainIndex ] = targetResidueIndex;
				topology.chainResidueCounts[ chainIndex ] = static_cast<Index>( chain.residueIndexes.size() );

				for ( const Index residueIndex : chain.residueIndexes )
				{
					if ( _stopToken.stop_requested() )
					{
						return;
					}

					const Residue & residue = residues[ residueIndex ];

					topology.residueChainIndexes[ targetResidueIndex ]	   = chainIndex;
					topology.residueFirstAtomIndexes[ targetResidueIndex ] = targetAtomIndex;
					topology.residueAtomCounts[ targetResidueIndex ] = static_cast<Index>( residue.atomIndexes.size() );

					if ( residue.isArtificial )
					{
						_fillArtificialResidue( targetResidueIndex, topology );
					}
					else
					{
						_fillResidue(
							p_categories, residue.sourceResidueIndex, targetResidueIndex, topology, residueNameIdMap
						);
						oldResidueToNewResidue[ residue.sourceResidueIndex ] = targetResidueIndex;
					}

					for ( const Index sourceAtomIndex : residue.atomIndexes )
					{
						oldAtomToNewAtom[ sourceAtomIndex ]		= targetAtomIndex;
						_atomOriginalIndexes[ targetAtomIndex ] = sourceAtomIndex;

						_fillAtom( sourceAtomIndex, targetAtomIndex, targetResidueIndex, topology, atomNameIdMap );
						targetAtomIndex++;
					}

					targetResidueIndex++;
				}
			}

			_shrinkCategoryResidues( topology );
			_fillBonds( topology, p_molecule, oldAtomToNewAtom );
			_remapFirstFrame();
			_computeSpatialData( _firstFrame, p_aabb, p_atomGrid );
			_recomputeMissingData( topology, _firstFrame, p_atomGrid );
			p_topology = std::move( topology );
			// Keep track of original atom indexes for trajectory remapping.
			p_topology.atomOriginalIndexes		  = _atomOriginalIndexes;
			p_topology.atomIndexesFromOriginal	  = std::move( oldAtomToNewAtom );
			p_topology.residueIndexesFromOriginal = std::move( oldResidueToNewResidue );
		}

		void _remapFirstFrame()
		{
			Frame remappedFirstFrame;
			remappedFirstFrame.resize( _atomOriginalIndexes.size() );
			for ( Index atomIndex = 0; atomIndex < static_cast<Index>( _atomOriginalIndexes.size() ); ++atomIndex )
			{
				remappedFirstFrame[ atomIndex ] = _firstFrame[ _atomOriginalIndexes[ atomIndex ] ];
			}
			_firstFrame = std::move( remappedFirstFrame );
		}

		static uint _getNameId(
			std::vector<std::string> & p_dictionary,
			NameIdMap &				   p_nameIdMap,
			const std::string &		   p_name
		)
		{
			const auto [ it, inserted ] = p_nameIdMap.try_emplace( p_name, static_cast<uint>( p_dictionary.size() ) );
			if ( inserted )
			{
				p_dictionary.emplace_back( p_name );
			}
			return it->second;
		}

		static void _shrinkCategoryResidues( Topology & p_topology )
		{
			for ( std::vector<Index> & residues : p_topology.categoryResidues )
			{
				residues.shrink_to_fit();
			}
		}

		static void _fillArtificialResidue( const Index p_targetResidueIndex, Topology & p_topology )
		{
			p_topology.residueOriginalIds[ p_targetResidueIndex ] = INVALID_INDEX;
			p_topology.residueSymbols[ p_targetResidueIndex ]	  = Residue::SYMBOL::UNKNOWN;
			p_topology.residueNameIds[ p_targetResidueIndex ]	  = 0;
			p_topology.residueCategories[ p_targetResidueIndex ]  = Category::TYPE::UNKNOWN;
			p_topology.categoryResidues[ toUnderlying( Category::TYPE::UNKNOWN ) ].push_back( p_targetResidueIndex );
			p_topology.residueSecondaryStructureTypes[ p_targetResidueIndex ] = SecondaryStructure::TYPE::UNKNOWN;
		}

		void _fillResidue(
			const Category::Dictionary & p_categories,
			const Index					 p_sourceResidueIndex,
			const Index					 p_targetResidueIndex,
			Topology &					 p_topology,
			NameIdMap &					 p_residueNameIdMap
		)
		{
			_currentResidue = &( ( *_residues )[ p_sourceResidueIndex ] );

			const std::string residueName = _currentResidue->name();
			const Index		  residueId	  = static_cast<Index>( _currentResidue->id().value_or( INVALID_INDEX ) );

			p_topology.residueOriginalIds[ p_targetResidueIndex ] = residueId;
			p_topology.residueSymbols[ p_targetResidueIndex ]	  = Residue::getSymbolFromName( residueName );
			p_topology.residueNameIds[ p_targetResidueIndex ]
				= _getNameId( p_topology.residueNameDictionary, p_residueNameIdMap, residueName );

			const Category::TYPE category						 = Category::get( p_categories, residueName );
			p_topology.residueCategories[ p_targetResidueIndex ] = category;
			p_topology.categoryResidues[ toUnderlying( category ) ].push_back( p_targetResidueIndex );

			const std::string ss = _residueStringProp( "secondary_structure" );
			if ( not ss.empty() )
			{
				p_topology.residueSecondaryStructureTypes[ p_targetResidueIndex ]
					= SecondaryStructure::pdbFormattedToEnum( ss );
				_hasSecondaryStructureData = true;
			}
		}

		void _fillAtom(
			const Index p_sourceAtomIndex,
			const Index p_targetAtomIndex,
			const Index p_targetResidueIndex,
			Topology &	p_topology,
			NameIdMap & p_atomNameIdMap
		)
		{
			_currentAtom	  = &_currentFrame[ p_sourceAtomIndex ];
			_currentAtomIndex = p_sourceAtomIndex;

			const Atom::SYMBOL atomSymbol = Atom::getSymbolFromString( _currentAtom->type() );

			p_topology.atomResidueIndexes[ p_targetAtomIndex ] = p_targetResidueIndex;
			p_topology.atomNameIds[ p_targetAtomIndex ]
				= _getNameId( p_topology.atomNameDictionary, p_atomNameIdMap, _currentAtom->name() );
			p_topology.atomSymbols[ p_targetAtomIndex ] = atomSymbol;
		}

		void _fillBonds(
			Topology &					 p_topology,
			Molecules &					 p_molecule,
			const std::span<const Index> p_oldAtomToNewAtom = {}
		)
		{
			std::vector<Index> validBondIndexes;
			validBondIndexes.reserve( _bonds->size() );

			for ( Index bondIdx = 0; bondIdx < static_cast<Index>( _bonds->size() ); ++bondIdx )
			{
				if ( _stopToken.stop_requested() )
				{
					return;
				}

				const chemfiles::Bond & bond		  = ( *_bonds )[ bondIdx ];
				Index					firstAtomIdx  = static_cast<Index>( bond[ 0 ] );
				Index					secondAtomIdx = static_cast<Index>( bond[ 1 ] );

				if ( not p_oldAtomToNewAtom.empty() )
				{
					if ( firstAtomIdx >= p_oldAtomToNewAtom.size() || secondAtomIdx >= p_oldAtomToNewAtom.size() )
					{
						VTX_WARNING( "Bond {} has an atom with invalid source index. Skipping.", bondIdx );
						continue;
					}

					firstAtomIdx  = p_oldAtomToNewAtom[ firstAtomIdx ];
					secondAtomIdx = p_oldAtomToNewAtom[ secondAtomIdx ];
				}

				if ( firstAtomIdx >= p_topology.getAtomCount() || secondAtomIdx >= p_topology.getAtomCount() )
				{
					VTX_WARNING( "Bond {} has an atom with invalid index. Skipping.", bondIdx );
					continue;
				}

				validBondIndexes.emplace_back( bondIdx );
			}

			p_topology.initBonds( static_cast<Index>( validBondIndexes.size() ) );

			for ( Index bondIdx = 0; bondIdx < static_cast<Index>( validBondIndexes.size() ); ++bondIdx )
			{
				if ( _stopToken.stop_requested() )
				{
					return;
				}

				_fillBond( validBondIndexes[ bondIdx ], bondIdx, p_topology, p_molecule, p_oldAtomToNewAtom );
			}

			std::list<IndexRangeList> & mergedMolecules = p_molecule.molecules;
			if ( mergedMolecules.size() > 1 )
			{
				for ( size_t it_sweepNum = 0; it_sweepNum < mergedMolecules.size() - 1; )
				{
					IndexRangeList & currentMolecule   = mergedMolecules.back();
					IndexRangeList & referenceMolecule = *std::next( mergedMolecules.begin(), it_sweepNum );
					bool			 mergeMolecules	   = false;
					for ( auto it_currentMoleculeRange = currentMolecule.rangeBegin();
						  it_currentMoleculeRange != currentMolecule.rangeEnd();
						  it_currentMoleculeRange++ )
					{
						if ( referenceMolecule.intersects( *it_currentMoleculeRange ) )
						{
							mergeMolecules = true;
							break;
						}
					}
					if ( mergeMolecules )
					{
						referenceMolecule.mergeInPlace( currentMolecule );
						mergedMolecules.pop_back();
						it_sweepNum = 0;
					}
					else
					{
						it_sweepNum++;
					}
				}
			}
			p_molecule.molecules.sort( []( const IndexRangeList & p_l, const IndexRangeList & p_r )
									   { return p_l.size() > p_r.size(); } );
			// std::ranges::sort(
			//	p_molecule.molecules,
			//	[]( const IndexRangeList & p_l, const IndexRangeList & p_r ) { return p_l.size() > p_r.size(); }
			//);
			if ( p_molecule.molecules.size() > 0
				 and std::ranges::any_of(
					 p_molecule.molecules, []( const Core::Struct::IndexRangeList & mol ) { return mol.size() > 1; }
				 ) )
			{
				p_molecule.noBonds = false;
			}

			assert( p_topology.getBondCount() == static_cast<Index>( validBondIndexes.size() ) );
		}

		void _fillBond(
			const Index					 p_sourceBondIndex,
			const Index					 p_targetBondIndex,
			Topology &					 p_topology,
			Molecules &					 p_molecule,
			const std::span<const Index> p_oldAtomToNewAtom = {}
		) const
		{
			const std::vector<chemfiles::Bond::BondOrder> & bondOrders = _topology.bond_orders();
			const chemfiles::Bond &							bond	   = ( *_bonds )[ p_sourceBondIndex ];
			Index											firstAtom  = static_cast<Index>( bond[ 0 ] );
			Index											secondAtom = static_cast<Index>( bond[ 1 ] );

			if ( not p_oldAtomToNewAtom.empty() )
			{
				if ( firstAtom >= p_oldAtomToNewAtom.size() || secondAtom >= p_oldAtomToNewAtom.size() )
				{
					VTX_WARNING( "Bond {} has an atom with invalid source index. Skipping.", p_sourceBondIndex );
					return;
				}

				firstAtom  = p_oldAtomToNewAtom[ firstAtom ];
				secondAtom = p_oldAtomToNewAtom[ secondAtom ];
			}

			const Bond::ORDER bondOrder
				= p_sourceBondIndex < bondOrders.size()
					  ? static_cast<Bond::ORDER>( static_cast<int>( bondOrders[ p_sourceBondIndex ] ) )
					  : Bond::ORDER::UNKNOWN;

			p_topology.bondPairAtomIndexes[ static_cast<size_t>( p_targetBondIndex ) * 2 ]	   = firstAtom;
			p_topology.bondPairAtomIndexes[ static_cast<size_t>( p_targetBondIndex ) * 2 + 1 ] = secondAtom;
			p_topology.bondOrders[ p_targetBondIndex ]										   = bondOrder;

			bool mustCreateNewMolecule = true;
			for ( auto & it_molecule : p_molecule.molecules )
			{
				bool containsFirstAtom	= it_molecule.contains( firstAtom );
				bool containsSecondAtom = it_molecule.contains( secondAtom );
				if ( containsFirstAtom and containsSecondAtom )
				{
					mustCreateNewMolecule = false;
					break;
				}
				else if ( containsFirstAtom )
				{
					it_molecule.addRange( secondAtom );
					mustCreateNewMolecule = false;
					break;
				}
				else if ( containsSecondAtom )
				{
					it_molecule.addRange( firstAtom );
					mustCreateNewMolecule = false;
					break;
				}
			}

			if ( mustCreateNewMolecule ) // No molecule contains current bond. Ne need to create a new molecule
			{
				// We use emplace_front because although not garanteed, bonds from the same molecule are likely to
				// be consecutive. By inserting it up front, we reduce the likelyhood of iterating over all
				// molecules to find common atom.
				p_molecule.molecules.emplace_front(
					Core::Struct::IndexRangeList { std::initializer_list<Index> { firstAtom, secondAtom } }
				);
			}
		}

		void _recomputeMissingData(
			Topology &							 p_topology,
			const Frame &						 p_positions,
			const VTX::Util::Math::Grid<Index> & p_atomGrid
		) const
		{
			assert( p_positions.size() == p_topology.getAtomCount() );

			const bool recomputeMissingBonds = Enum::hasAnyBit( _readerOption, READER_OPTION::RECOMPUTE_MISSING_BONDS );

			if ( recomputeMissingBonds )
			{
				Util::BondRecomputation::recomputeBonds( p_topology, p_positions, p_atomGrid );
			}

			if ( Enum::hasAnyBit( _readerOption, READER_OPTION::GUESS_UNKNOWN_BOND_ORDERS ) )
			{
				Util::recomputeBondOrders( p_topology, p_positions );
			}
			if ( Enum::hasAnyBit( _readerOption, READER_OPTION::COMPUTE_MISSING_SECONDARY_STRUCTURE )
				 && not _hasSecondaryStructureData )
			{
				Util::SecondaryStructure::assignSecondaryStructure( p_topology, p_positions );
			}
		}

		static Vec3f _toVec3f( const chemfiles::Vector3D & p_position ) noexcept
		{ return Vec3f( p_position[ 0 ], p_position[ 1 ], p_position[ 2 ] ); }
	};

	void SystemReader::Del::operator()( Impl * const p_impl ) noexcept { std::default_delete<Impl> {}( p_impl ); }

	SystemReader::SystemReader(
		const FilePath &	p_path,
		const READER_OPTION p_options,
		const StopToken &	p_stopToken
	) : _impl( new Impl( p_path, p_options, p_stopToken ) )
	{
	}

	SystemReader::SystemReader(
		MemoryBuffer &&		p_buffer,
		const FilePath &	p_path,
		const READER_OPTION p_options,
		const StopToken &	p_stopToken
	) : _impl( new Impl( std::move( p_buffer ), p_path, p_options, p_stopToken ) )
	{
	}

	void SystemReader::get( const Category::Dictionary & p_d, Topology & p_t, Metadata & p_m, Molecules & p_p )
	{
		VTX::Util::Math::AABB		 aabb;
		VTX::Util::Math::Grid<Index> atomGrid;
		_impl->get( p_d, p_t, p_m, aabb, atomGrid, p_p );
	}

	void SystemReader::get(
		const Category::Dictionary &   p_d,
		Topology &					   p_t,
		Metadata &					   p_m,
		VTX::Util::Math::AABB &		   p_a,
		VTX::Util::Math::Grid<Index> & p_g,
		Molecules &					   p_p
	)
	{ _impl->get( p_d, p_t, p_m, p_a, p_g, p_p ); }

	void SystemReader::get( Frame & p_f, const FrameIndex p_i ) { _impl->get( p_i, p_f ); }

	void SystemReader::releaseTopologyData() { _impl->releaseTopologyData(); }

	void SystemReader::setAtomOriginalIndexes( std::vector<Index> p_atomOriginalIndexes )
	{ _impl->setAtomOriginalIndexes( std::move( p_atomOriginalIndexes ) ); }

	void SystemReader::set( const StopToken & p_ ) noexcept { _impl->set( p_ ); }

	size_t SystemReader::frameCount() const { return _impl->frameCount(); }

} // namespace VTX::IO
