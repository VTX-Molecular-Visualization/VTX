#include "app/helper/property.hpp"
#include <unordered_set>
#include <util/string.hpp>

namespace VTX::App::Helper::Property
{
	using App::System::E_VALUE_TYPE;

	std::optional<E_VALUE_TYPE> detectType( const Util::Json::Document & p_document, const Util::Json::FieldPath & p_path )
	{
		const Util::Json::FieldAnalysis analysis = Util::Json::analyzeField( p_document, p_path );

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

	App::System::PropertyValues readValues(
		const Util::Json::Document &  p_document,
		const Util::Json::FieldPath & p_path,
		const E_VALUE_TYPE			  p_type
	)
	{
		switch ( p_type )
		{
		case E_VALUE_TYPE::INT: return Util::Json::readField<int64_t>( p_document, p_path );
		case E_VALUE_TYPE::DOUBLE: return Util::Json::readField<double>( p_document, p_path );
		case E_VALUE_TYPE::STRING:
		default: return Util::Json::readField<std::string>( p_document, p_path );
		}
	}

	std::vector<std::string> getNames(
		const std::vector<Util::Json::FieldPath> & p_paths,
		const std::vector<std::string> &		   p_requestedNames
	)
	{
		std::vector<std::string> names( p_paths.size() );

		std::unordered_set<std::string> taken;
		const auto exists = [ &taken ]( const std::string_view p_name ) { return taken.contains( std::string( p_name ) ); };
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
				const std::string key = Util::String::trim( Util::Json::getLastKey( p_paths[ i ] ) );
				assign( i, key.empty() ? "property" : key );
			}
		}

		return names;
	}

	App::System::PropertyValue getValue( const App::System::PropertyValues & p_values, const size_t p_index )
	{
		return std::visit(
			[ p_index ]( const auto & p_vector ) -> App::System::PropertyValue { return p_vector[ p_index ]; }, p_values
		);
	}

	std::map<std::string, App::System::PropertyValue> getValues(
		const Entity					  p_system,
		const Core::Struct::E_SYSTEM_ITEM p_scope,
		const Index						  p_index
	)
	{
		std::map<std::string, App::System::PropertyValue> values;

		const auto * const property = REG().try_get<App::System::Property>( p_system );
		if ( property == nullptr )
		{
			return values;
		}

		const auto & properties = p_scope == Core::Struct::E_SYSTEM_ITEM::ATOM ? property->atoms : property->residues;
		for ( const auto & [ name, propertyValues ] : properties )
		{
			if ( p_index < std::visit( []( const auto & p_vector ) { return p_vector.size(); }, propertyValues ) )
			{
				values.emplace( name, getValue( propertyValues, p_index ) );
			}
		}

		return values;
	}

	std::optional<App::System::PropertyValue> getValue(
		const Entity					  p_system,
		const Core::Struct::E_SYSTEM_ITEM p_scope,
		const Index						  p_index,
		const std::string_view			  p_name
	)
	{
		const auto * const property = REG().try_get<App::System::Property>( p_system );
		if ( property == nullptr )
		{
			return std::nullopt;
		}

		const auto & properties = p_scope == Core::Struct::E_SYSTEM_ITEM::ATOM ? property->atoms : property->residues;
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
		const auto * const property = REG().try_get<App::System::Property>( p_system );
		if ( property == nullptr )
		{
			return false;
		}

		const auto & properties = p_scope == Core::Struct::E_SYSTEM_ITEM::ATOM ? property->atoms : property->residues;
		return properties.contains( std::string( p_name ) );
	}
} // namespace VTX::App::Helper::Property
