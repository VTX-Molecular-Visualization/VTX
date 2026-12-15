#include "app/action/property.hpp"
#include "app/helper/property.hpp"
#include <core/struct/molecule.hpp>
#include <optional>
#include <type_traits>
#include <util/constants.hpp>
#include <util/exceptions.hpp>
#include <utility>
#include <variant>

namespace VTX::App::Action::Property
{

	void Import::execute(
		const Entity					 p_system,
		const VTX::IO::Json::Document &	 p_document,
		const std::vector<ImportField> & p_fields
	)
	{
		const Core::Struct::Topology & topology		= REG().get<Core::Struct::Topology>( p_system );
		const size_t				   atomCount	= topology.getAtomCount();
		const size_t				   residueCount = topology.getOriginalResidueCount();

		std::vector<VTX::IO::Json::FieldPath> paths;
		std::vector<std::string>			  requestedNames;
		paths.reserve( p_fields.size() );
		requestedNames.reserve( p_fields.size() );
		for ( const ImportField & field : p_fields )
		{
			paths.push_back( field.path );
			requestedNames.push_back( field.name );
		}
		const std::vector<std::string> names = Helper::Property::getNames( paths, requestedNames );

		struct PendingProperty
		{
			Core::Struct::E_SYSTEM_ITEM	 scope;
			Core::Struct::PropertyValues values;
		};

		std::vector<PendingProperty> pendingProperties;
		pendingProperties.reserve( p_fields.size() );

		for ( const ImportField & field : p_fields )
		{
			const std::string path		 = VTX::IO::Json::toString( field.path );
			const size_t	  valueCount = VTX::IO::Json::resolve( p_document, field.path ).size();

			const std::optional<Core::Struct::E_VALUE_TYPE> type
				= Helper::Property::detectType( p_document, field.path );
			if ( not type )
			{
				throw VTXException( "Property path \"{}\" has mixed or missing values", path );
			}

			Core::Struct::E_SYSTEM_ITEM scope;
			if ( field.scope )
			{
				scope = *field.scope;
			}
			else if ( valueCount == atomCount )
			{
				scope = Core::Struct::E_SYSTEM_ITEM::ATOM;
			}
			else
			{
				scope = Core::Struct::E_SYSTEM_ITEM::RESIDUE;
			}

			const bool validScope
				= scope == Core::Struct::E_SYSTEM_ITEM::ATOM || scope == Core::Struct::E_SYSTEM_ITEM::RESIDUE;
			const size_t expectedCount = scope == Core::Struct::E_SYSTEM_ITEM::ATOM ? atomCount : residueCount;
			if ( not validScope || valueCount != expectedCount )
			{
				throw VTXException(
					"Property path \"{}\" has {} values, the system has {} atoms and {} residues",
					path,
					valueCount,
					atomCount,
					residueCount
				);
			}

			pendingProperties.push_back(
				PendingProperty { scope, Helper::Property::readValues( p_document, field.path, *type ) }
			);
		}

		for ( size_t i = 0; i < pendingProperties.size(); ++i )
		{
			Set().execute(
				p_system, names[ i ], pendingProperties[ i ].scope, std::move( pendingProperties[ i ].values )
			);
		}
	}

	namespace
	{
		std::function<Index( const Index & )> originalIndexGetter(
			const Core::Struct::E_SYSTEM_ITEM p_scope,
			const Core::Struct::Topology &	  p_topology
		)
		{
			switch ( p_scope )
			{
			case Core::Struct::E_SYSTEM_ITEM::ATOM:
				return [ topology = p_topology ]( const Index & p_index )
				{
					auto out = topology.getAtomOriginalIndex( p_index );
					if ( out )
					{
						return out.value();
					}
					return p_index;
				};
			case Core::Struct::E_SYSTEM_ITEM::RESIDUE:
				return [ topology = p_topology ]( const Index & p_index )
				{ return topology.getResidueIndexFromOriginal( p_index ); };
			case Core::Struct::E_SYSTEM_ITEM::MOLECULE: return []( const Index & p_index ) { return p_index; };
			default: return []( const Index & p_index ) { return p_index; };
			}
		}
	} // namespace

	void Set::execute(
		const Entity					  p_system,
		const std::string_view			  p_name,
		const Core::Struct::E_SYSTEM_ITEM p_scope,
		Core::Struct::PropertyValues	  p_values
	)
	{
		if ( p_scope != Core::Struct::E_SYSTEM_ITEM::ATOM and p_scope != Core::Struct::E_SYSTEM_ITEM::RESIDUE
			 and p_scope != Core::Struct::E_SYSTEM_ITEM::MOLECULE )
		{
			throw VTXException( "Unsupported scope for property \"{}\"", p_name );
		}

		const Core::Struct::Topology & topology = REG().get<Core::Struct::Topology>( p_system );
		size_t						   count	= 0;
		switch ( p_scope )
		{
		case Core::Struct::E_SYSTEM_ITEM::ATOM: count = topology.getAtomCount(); break;
		case Core::Struct::E_SYSTEM_ITEM::RESIDUE: count = topology.getResidueCount(); break;
		case Core::Struct::E_SYSTEM_ITEM::MOLECULE:
		{
			const Core::Struct::Molecules & molecules = REG().get<Core::Struct::Molecules>( p_system );
			count									  = molecules.molecules.size();
			break;
		}

		default: break;
		}
		const size_t originalCount
			= p_scope == Core::Struct::E_SYSTEM_ITEM::RESIDUE ? topology.getOriginalResidueCount() : count;
		const bool							  hasOriginalIndex	  = topology.atomIndexesFromOriginal.has_value();
		std::function<Index( const Index & )> indexesFromOriginal = originalIndexGetter( p_scope, topology );

		std::visit(
			[ & ]( auto & p_source )
			{
				if ( p_source.size() != originalCount )
				{
					throw VTXException(
						"Property \"{}\" has {} values, {} expected", p_name, p_source.size(), originalCount
					);
				}

				if ( not hasOriginalIndex )
				{
					return;
				}

				std::remove_cvref_t<decltype( p_source )> target( count );
				for ( Index originalIndex = 0; originalIndex < p_source.size(); ++originalIndex )
				{
					const Index index = indexesFromOriginal( originalIndex );
					if ( index != INVALID_INDEX )
					{
						target[ index ] = std::move( p_source[ originalIndex ] );
					}
				}
				p_source = std::move( target );
			},
			p_values
		);

		if ( not REG().all_of<Core::Struct::Property>( p_system ) )
		{
			REG().emplace<Core::Struct::Property>( p_system );
		}
		REG().patch<Core::Struct::Property>(
			p_system,
			[ & ]( Core::Struct::Property & p_property )
			{
				( Helper::Property::getProperties( p_scope, p_property ) )[ std::string( p_name ) ]
					= std::move( p_values );
			}
		);
	}

	void SetValue::execute(
		const Entity						p_system,
		const Core::Struct::E_SYSTEM_ITEM	p_scope,
		const Index							p_index,
		const std::string_view				p_name,
		const Core::Struct::PropertyValue & p_value
	)
	{
		if ( p_scope != Core::Struct::E_SYSTEM_ITEM::ATOM and p_scope != Core::Struct::E_SYSTEM_ITEM::RESIDUE
			 and p_scope != Core::Struct::E_SYSTEM_ITEM::MOLECULE )
		{
			throw VTXException( "Unsupported scope for property \"{}\"", p_name );
		}

		auto * const property = REG().try_get<Core::Struct::Property>( p_system );
		if ( property == nullptr )
		{
			throw VTXException( "System has no property" );
		}

		std::unordered_map<std::string, Core::Struct::PropertyValues> & properties
			= Helper::Property::getProperties( p_scope, *property );

		const auto it = properties.find( std::string( p_name ) );
		if ( it == properties.end() )
		{
			throw VTXException( "Unknown property \"{}\"", p_name );
		}

		std::visit(
			[ & ]( auto & p_values )
			{
				using Value = typename std::remove_cvref_t<decltype( p_values )>::value_type;

				if ( p_index >= p_values.size() )
				{
					throw VTXException( "Index {} out of range for property \"{}\"", p_index, p_name );
				}

				const Value * value = std::get_if<Value>( &p_value );

				Value promoted {};
				if constexpr ( std::is_same_v<Value, double> )
				{
					const int64_t * const integer = std::get_if<int64_t>( &p_value );
					if ( value == nullptr && integer != nullptr )
					{
						promoted = static_cast<double>( *integer );
						value	 = &promoted;
					}
				}

				if ( value == nullptr )
				{
					throw VTXException( "Value type does not match the type of property \"{}\"", p_name );
				}

				REG().patch<Core::Struct::Property>(
					p_system, [ & ]( Core::Struct::Property & ) { p_values[ p_index ] = *value; }
				);
			},
			it->second
		);
	}
} // namespace VTX::App::Action::Property
