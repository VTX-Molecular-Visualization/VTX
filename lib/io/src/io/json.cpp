#include "io/json.hpp"
#include <algorithm>
#include <util/constants.hpp>
#include <util/exceptions.hpp>

namespace VTX::IO::Json
{

	Document read( const FilePath & p_path )
	{
		const std::string content = VTX::Util::Filesystem::readPath( p_path );

		try
		{
			return Document::parse( content );
		}
		catch ( const nlohmann::json::parse_error & p_e )
		{
			throw IOException( "Can not parse {}: {}", p_path.string(), p_e.what() );
		}
	}

	void write( const FilePath & p_path, const Document & p_document, const int p_indent )
	{ VTX::Util::Filesystem::writeFile( p_path, p_document.dump( p_indent ) + '\n' ); }

	bool isValueArray( const Document & p_value )
	{
		return p_value.is_array() && not p_value.empty()
			   && std::none_of(
				   p_value.begin(),
				   p_value.end(),
				   []( const Document & p_element ) { return p_element.is_structured(); }
			   );
	}

	bool isObjectArray( const Document & p_value )
	{
		return p_value.is_array() && not p_value.empty()
			   && std::all_of(
				   p_value.begin(), p_value.end(), []( const Document & p_element ) { return p_element.is_object(); }
			   );
	}

	std::vector<std::string> getObjectFields( const Document & p_array )
	{
		std::vector<std::string> fields;
		for ( const Document & element : p_array )
		{
			for ( const auto & member : element.items() )
			{
				if ( std::ranges::find( fields, member.key() ) == fields.end() )
				{
					fields.push_back( member.key() );
				}
			}
		}
		return fields;
	}

	bool isValueField( const Document & p_array, const std::string & p_field )
	{
		bool found = false;
		for ( const Document & element : p_array )
		{
			const auto it = element.find( p_field );
			if ( it == element.end() )
			{
				continue;
			}
			if ( it->is_structured() )
			{
				return false;
			}
			found = true;
		}
		return found;
	}

	FieldPath parseFieldPath( const std::string_view p_path )
	{
		const Document::json_pointer pointer { std::string( p_path ) };

		FieldPath fieldPath { pointer, std::nullopt };
		if ( not pointer.empty() && not pointer.parent_pointer().empty() && pointer.parent_pointer().back() == WILDCARD )
		{
			fieldPath = FieldPath { pointer.parent_pointer().parent_pointer(), pointer.back() };
		}

		for ( Document::json_pointer parent = fieldPath.pointer; not parent.empty(); parent = parent.parent_pointer() )
		{
			if ( parent.back() == WILDCARD )
			{
				throw VTXException( "Invalid path \"{}\": \"*\" is only supported before the last key", p_path );
			}
		}

		return fieldPath;
	}

	std::string toString( const FieldPath & p_path )
	{
		return ( p_path.key ? p_path.pointer / std::string( WILDCARD ) / *p_path.key : p_path.pointer ).to_string();
	}

	std::string getLastKey( const FieldPath & p_path )
	{
		if ( p_path.key )
		{
			return *p_path.key;
		}
		return p_path.pointer.empty() ? std::string() : p_path.pointer.back();
	}

	const Document & resolve( const Document & p_document, const FieldPath & p_path )
	{
		if ( not p_document.contains( p_path.pointer ) )
		{
			throw VTXException( "Path \"{}\" not found", toString( p_path ) );
		}

		const Document & value = p_document.at( p_path.pointer );

		const bool valid
			= p_path.key ? isObjectArray( value ) && isValueField( value, *p_path.key ) : isValueArray( value );
		if ( not valid )
		{
			throw VTXException( "Path \"{}\" is not an array of values", toString( p_path ) );
		}

		return value;
	}

	const Document * getFieldValue( const Document & p_element, const std::optional<std::string> & p_key )
	{
		if ( not p_key )
		{
			return &p_element;
		}

		const auto it = p_element.find( *p_key );
		return it != p_element.end() ? &*it : nullptr;
	}

	FieldAnalysis analyzeField( const Document & p_document, const FieldPath & p_path )
	{
		FieldAnalysis analysis;

		for ( const Document & element : resolve( p_document, p_path ) )
		{
			if ( not analysis.allNumbers && not analysis.allStrings )
			{
				break;
			}

			const Document * const value = getFieldValue( element, p_path.key );

			if ( value != nullptr && value->is_number() )
			{
				analysis.allStrings	 = false;
				analysis.allIntegers = analysis.allIntegers && value->is_number_integer()
									   && ( not value->is_number_unsigned()
											|| value->get<uint64_t>() <= static_cast<uint64_t>( TypeMax<int64_t> ) );
			}
			else if ( value != nullptr && value->is_string() )
			{
				analysis.allNumbers	 = false;
				analysis.allIntegers = false;
			}
			else
			{
				analysis.allNumbers	 = false;
				analysis.allIntegers = false;
				analysis.allStrings	 = false;
			}
		}

		return analysis;
	}

	template<typename T>
	std::vector<T> readField( const Document & p_document, const FieldPath & p_path )
	{
		const Document & array = resolve( p_document, p_path );

		std::vector<T> values;
		values.reserve( array.size() );

		for ( const Document & element : array )
		{
			const Document * const value = getFieldValue( element, p_path.key );

			bool valid = value != nullptr;
			if constexpr ( std::is_same_v<T, std::string> )
			{
				valid = valid && value->is_string();
			}
			else if constexpr ( std::is_integral_v<T> )
			{
				valid = valid && value->is_number_integer();
			}
			else
			{
				valid = valid && value->is_number();
			}

			if ( not valid )
			{
				throw VTXException( "Invalid value at index {}", values.size() );
			}

			values.push_back( value->get<T>() );
		}

		return values;
	}

	template std::vector<int64_t>	  readField<int64_t>( const Document &, const FieldPath & );
	template std::vector<double>	  readField<double>( const Document &, const FieldPath & );
	template std::vector<std::string> readField<std::string>( const Document &, const FieldPath & );
} // namespace VTX::IO::Json
