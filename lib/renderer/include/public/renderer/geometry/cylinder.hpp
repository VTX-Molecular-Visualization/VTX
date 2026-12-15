#pragma once

#include "base_geometry.hpp"
#include "renderer/caches.hpp"
#include <string_view>

namespace VTX::Renderer::Geometry
{

	class Cylinder : public BaseGeometry
	{
	  public:
		static constexpr std::string_view VERTEX_LAYOUT_ATOMS		 = "Atoms";
		static constexpr std::string_view GEOMETRY_CYLINDERS		 = "Cylinders";
		static constexpr std::string_view INDEX_BONDS				 = "Index.Bonds";
		static constexpr std::string_view INDIRECT_CYLINDERS		 = "Indirect.Cylinders";
		static constexpr Desc::Binding	  BINDING_INDIRECT_CYLINDERS = 10;
		static constexpr uint32_t		  VERTICES_PER_BOND_ATOM	 = 3;

		Cylinder()
		{
			vertexLayout	 = Desc::Key { VERTEX_LAYOUT_ATOMS };
			indiceBuffer	 = INDEX_BONDS;
			indirectBuffer	 = INDIRECT_CYLINDERS;
			verticesPerIndex = VERTICES_PER_BOND_ATOM;
		}

		void clear() override
		{
			BaseGeometry::clear();
			_construction.clear();
		}

		void removeConstruction( const Desc::Handle p_handle ) { _construction.erase( p_handle ); }

		void registerSystem( const Desc::Handle p_handle, const Cache::System & p_data )
		{
			_construction[ p_handle ] = Construction { &p_data.data.topology->bondPairAtomIndexes };

			const std::vector<Index> & bonds = *_construction[ p_handle ].bonds;
			const Index				   count = static_cast<Index>( bonds.size() );

			_addRange( p_handle, count, p_data.data.topology->getAtomCount() );

			auto & indiceBuffer = _indices( p_handle );
			indiceBuffer		= bonds;
		}

		void setVisibility( const Desc::Handle p_handle, const Util::Math::BitSet & p_visibility )
		{
			if ( not _hasRange( p_handle ) )
			{
				return;
			}

			const auto constructionIt = _construction.find( p_handle );
			if ( constructionIt == _construction.end() )
			{
				return;
			}

			auto &					   indiceBuffer = _indices( p_handle );
			const std::vector<Index> & bonds		= *constructionIt->second.bonds;

			indiceBuffer.clear();
			for ( Index i = 0; i < bonds.size(); i += 2 )
			{
				if ( p_visibility.test( bonds[ i ] ) && p_visibility.test( bonds[ i + 1 ] ) )
				{
					indiceBuffer.emplace_back( bonds[ i ] );
					indiceBuffer.emplace_back( bonds[ i + 1 ] );
				}
			}
		}

	  private:
		struct Construction
		{
			const std::vector<Index> * bonds;
		};

		std::unordered_map<Desc::Handle, Construction> _construction;
	};
} // namespace VTX::Renderer::Geometry
