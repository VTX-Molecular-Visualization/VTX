#include "app/helper/property.hpp"

namespace VTX::App::Helper::Property
{
	using App::System::E_VALUE_TYPE;

	Detection detectTypes( const Util::Json::Document & p_document, const Util::Json::FieldPath & p_path )
	{
		const Util::Json::FieldAnalysis analysis = Util::Json::analyzeField( p_document, p_path );

		if ( analysis.allNumbers )
		{
			if ( analysis.allIntegers )
			{
				return Detection {
					{ E_VALUE_TYPE::INT, E_VALUE_TYPE::FLOAT, E_VALUE_TYPE::DOUBLE, E_VALUE_TYPE::STRING }
				};
			}
			return Detection { { E_VALUE_TYPE::FLOAT, E_VALUE_TYPE::DOUBLE, E_VALUE_TYPE::STRING } };
		}

		if ( analysis.allStrings )
		{
			Detection detection { { E_VALUE_TYPE::STRING } };
			if ( analysis.allIntStrings )
			{
				detection.types.push_back( E_VALUE_TYPE::INT );
			}
			if ( analysis.allFloatStrings )
			{
				detection.types.push_back( E_VALUE_TYPE::FLOAT );
				detection.types.push_back( E_VALUE_TYPE::DOUBLE );
			}
			return detection;
		}

		return Detection { { E_VALUE_TYPE::STRING }, true };
	}

	App::System::PropertyValues readValues(
		const Util::Json::Document &  p_document,
		const Util::Json::FieldPath & p_path,
		const E_VALUE_TYPE			  p_type
	)
	{
		switch ( p_type )
		{
		case E_VALUE_TYPE::INT: return Util::Json::readField<int>( p_document, p_path );
		case E_VALUE_TYPE::FLOAT: return Util::Json::readField<float>( p_document, p_path );
		case E_VALUE_TYPE::DOUBLE: return Util::Json::readField<double>( p_document, p_path );
		case E_VALUE_TYPE::STRING:
		default: return Util::Json::readField<std::string>( p_document, p_path );
		}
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
} // namespace VTX::App::Helper::Property
