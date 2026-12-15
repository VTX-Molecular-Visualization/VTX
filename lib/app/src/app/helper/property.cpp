#include "app/helper/property.hpp"
#include "app/system/selection.hpp"
#include <algorithm>
#include <set>
#include <unordered_set>
#include <util/string.hpp>
#include <utility>

namespace VTX::App::Helper::Property
{
	using Core::Struct::E_VALUE_TYPE;

	std::optional<E_VALUE_TYPE> detectType(
		const VTX::IO::Json::Document &	 p_document,
		const VTX::IO::Json::FieldPath & p_path
	)
	{
		const VTX::IO::Json::FieldAnalysis analysis = VTX::IO::Json::analyzeField( p_document, p_path );

		if ( analysis.allIntegers )
		{
			return E_VALUE_TYPE::INT;
		}
		if ( analysis.allNumbers )
		{
			return E_VALUE_TYPE::DOUBLE;
		}
		if ( analysis.allStrings )
		{
			return E_VALUE_TYPE::STRING;
		}
		return std::nullopt;
	}

	Core::Struct::PropertyValues readValues(
		const VTX::IO::Json::Document &	 p_document,
		const VTX::IO::Json::FieldPath & p_path,
		const E_VALUE_TYPE				 p_type
	)
	{
		switch ( p_type )
		{
		case E_VALUE_TYPE::INT: return VTX::IO::Json::readField<int64_t>( p_document, p_path );
		case E_VALUE_TYPE::DOUBLE: return VTX::IO::Json::readField<double>( p_document, p_path );
		case E_VALUE_TYPE::STRING:
		default: return VTX::IO::Json::readField<std::string>( p_document, p_path );
		}
	}

	std::vector<std::string> getNames(
		const std::vector<VTX::IO::Json::FieldPath> & p_paths,
		const std::vector<std::string> &			  p_requestedNames
	)
	{
		std::vector<std::string> names( p_paths.size() );

		std::unordered_set<std::string> taken;
		const auto						exists
			= [ &taken ]( const std::string_view p_name ) { return taken.contains( std::string( p_name ) ); };
		const auto assign = [ & ]( const size_t p_index, const std::string & p_name )
		{
			names[ p_index ] = Util::String::generateUniqueName( p_name, exists );
			taken.insert( names[ p_index ] );
		};

		for ( size_t i = 0; i < p_paths.size() && i < p_requestedNames.size(); ++i )
		{
			const std::string requested = Util::String::trim( p_requestedNames[ i ] );
			if ( not requested.empty() )
			{
				assign( i, requested );
			}
		}

		for ( size_t i = 0; i < p_paths.size(); ++i )
		{
			if ( names[ i ].empty() )
			{
				const std::string key = Util::String::trim( VTX::IO::Json::getLastKey( p_paths[ i ] ) );
				assign( i, key.empty() ? "property" : key );
			}
		}

		return names;
	}

	Core::Struct::PropertyValue getValue( const Core::Struct::PropertyValues & p_values, const size_t p_index )
	{
		return std::visit(
			[ p_index ]( const auto & p_vector ) -> Core::Struct::PropertyValue { return p_vector[ p_index ]; },
			p_values
		);
	}

	std::map<std::string, Core::Struct::PropertyValue> getValues(
		const Entity					  p_system,
		const Core::Struct::E_SYSTEM_ITEM p_scope,
		const Index						  p_index
	)
	{
		std::map<std::string, Core::Struct::PropertyValue> values;

		const auto * const property = REG().try_get<Core::Struct::Property>( p_system );
		if ( property == nullptr )
		{
			return values;
		}

		const auto & properties = Helper::Property::getProperties( p_scope, *property );
		for ( const auto & [ name, propertyValues ] : properties )
		{
			if ( p_index < std::visit( []( const auto & p_vector ) { return p_vector.size(); }, propertyValues ) )
			{
				values.emplace( name, getValue( propertyValues, p_index ) );
			}
		}

		return values;
	}

	std::optional<Core::Struct::PropertyValue> getValue(
		const Entity					  p_system,
		const Core::Struct::E_SYSTEM_ITEM p_scope,
		const Index						  p_index,
		const std::string_view			  p_name
	)
	{
		const auto * const property = REG().try_get<Core::Struct::Property>( p_system );
		if ( property == nullptr )
		{
			return std::nullopt;
		}

		const auto & properties = Helper::Property::getProperties( p_scope, *property );
		const auto	 it			= properties.find( std::string( p_name ) );
		if ( it == properties.end()
			 || p_index >= std::visit( []( const auto & p_vector ) { return p_vector.size(); }, it->second ) )
		{
			return std::nullopt;
		}

		return getValue( it->second, p_index );
	}

	bool hasProperty( const Entity p_system, const Core::Struct::E_SYSTEM_ITEM p_scope, const std::string_view p_name )
	{
		const auto * const property = REG().try_get<Core::Struct::Property>( p_system );
		if ( property == nullptr )
		{
			return false;
		}

		const auto & properties = Helper::Property::getProperties( p_scope, *property );
		return properties.contains( std::string( p_name ) );
	}

	bool isNumericProperty(
		const Entity					  p_system,
		const Core::Struct::E_SYSTEM_ITEM p_scope,
		const std::string_view			  p_name
	)
	{
		const auto * const property = REG().try_get<Core::Struct::Property>( p_system );
		if ( property == nullptr )
		{
			return false;
		}

		const auto & properties = Helper::Property::getProperties( p_scope, *property );
		const auto	 it			= properties.find( std::string( p_name ) );
		if ( it == properties.end() )
		{
			return false;
		}

		return not std::holds_alternative<std::vector<std::string>>( it->second );
	}

	std::vector<std::string> getNumericNames( const Entity p_system, const Core::Struct::E_SYSTEM_ITEM p_scope )
	{
		std::vector<std::string> names;

		const auto * const property = REG().try_get<Core::Struct::Property>( p_system );
		if ( property == nullptr )
		{
			return names;
		}

		const auto & properties = Helper::Property::getProperties( p_scope, *property );
		for ( const auto & [ name, values ] : properties )
		{
			if ( not std::holds_alternative<std::vector<std::string>>( values ) )
			{
				names.push_back( name );
			}
		}

		std::sort( names.begin(), names.end() );

		return names;
	}

	std::vector<PropertyName> getNumericProperties( const Entity p_system )
	{
		std::vector<PropertyName> properties;
		for ( const Core::Struct::E_SYSTEM_ITEM scope : { Core::Struct::E_SYSTEM_ITEM::ATOM,
														  Core::Struct::E_SYSTEM_ITEM::RESIDUE,
														  Core::Struct::E_SYSTEM_ITEM::MOLECULE } )
		{
			for ( std::string & name : getNumericNames( p_system, scope ) )
			{
				properties.push_back( { std::move( name ), scope } );
			}
		}

		std::sort( properties.begin(), properties.end() );

		return properties;
	}

	std::vector<PropertyName> getSelectedNumericProperties()
	{
		std::set<PropertyName> properties;
		for ( const auto & [ entity, selection ] : REG().view<App::System::Selection>().each() )
		{
			if ( selection.atoms.none() )
			{
				continue;
			}

			for ( PropertyName & property : getNumericProperties( entity ) )
			{
				properties.insert( std::move( property ) );
			}
		}

		return { properties.begin(), properties.end() };
	}

	std::unordered_map<std::string, Core::Struct::PropertyValues> & getProperties(
		const Core::Struct::E_SYSTEM_ITEM p_scope,
		Core::Struct::Property &		  p_value
	)
	{
		switch ( p_scope )
		{
		case Core::Struct::E_SYSTEM_ITEM::ATOM: return p_value.atoms;
		case Core::Struct::E_SYSTEM_ITEM::MOLECULE: return p_value.molecules;
		case Core::Struct::E_SYSTEM_ITEM::RESIDUE: return p_value.residues;
		}
		return p_value.residues;
	}

	const std::unordered_map<std::string, Core::Struct::PropertyValues> & getProperties(
		const Core::Struct::E_SYSTEM_ITEM p_scope,
		const Core::Struct::Property &	  p_value
	)
	{
		switch ( p_scope )
		{
		case Core::Struct::E_SYSTEM_ITEM::ATOM: return p_value.atoms;
		case Core::Struct::E_SYSTEM_ITEM::MOLECULE: return p_value.molecules;
		case Core::Struct::E_SYSTEM_ITEM::RESIDUE: return p_value.residues;
		}
		return p_value.residues;
	}
} // namespace VTX::App::Helper::Property
