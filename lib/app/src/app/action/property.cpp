#include "app/action/property.hpp"
#include "app/helper/property.hpp"
#include <cmath>
#include <optional>
#include <type_traits>
#include <util/constants.hpp>
#include <util/exceptions.hpp>
#include <utility>
#include <variant>

namespace VTX::App::Action::Property
{
	namespace
	{
		template<typename T>
		T convertValue( const App::System::PropertyValue & p_value )
		{
			return std::visit(
				[]( const auto & p_source ) -> T
				{
					using Source = std::remove_cvref_t<decltype( p_source )>;

					if constexpr ( std::is_same_v<Source, T> )
					{
						return p_source;
					}
					else if constexpr ( std::is_same_v<Source, std::string> || std::is_same_v<T, std::string> )
					{
						throw VTXException( "Value type does not match the property type" );
					}
					else if constexpr ( std::is_integral_v<T> && std::is_floating_point_v<Source> )
					{
						if ( p_source != std::trunc( p_source ) || p_source < TypeMin<T> || p_source > TypeMax<T> )
						{
							throw VTXException( "Value {} is not an integer", p_source );
						}
						return static_cast<T>( p_source );
					}
					else
					{
						return static_cast<T>( p_source );
					}
				},
				p_value
			);
		}
	} // namespace

	void Import::execute( const Entity p_system, const FilePath & p_path, const std::vector<std::string> & p_paths )
	{
		const Util::Json::Document	   document		= Util::Json::read( p_path );
		const Core::Struct::Topology & topology		= REG().get<Core::Struct::Topology>( p_system );
		const size_t				   atomCount	= topology.getAtomCount();
		const size_t				   residueCount = topology.getOriginalResidueCount();

		for ( const std::string & path : p_paths )
		{
			const Util::Json::FieldPath		  fieldPath	 = Util::Json::parseFieldPath( path );
			const size_t					  valueCount = Util::Json::resolve( document, fieldPath ).size();
			const Helper::Property::Detection detection	 = Helper::Property::detectTypes( document, fieldPath );

			// Detect scope base on the number of values.
			Core::Struct::E_SYSTEM_ITEM scope;
			if ( valueCount == atomCount )
			{
				scope = Core::Struct::E_SYSTEM_ITEM::ATOM;
			}
			else if ( valueCount == residueCount )
			{
				scope = Core::Struct::E_SYSTEM_ITEM::RESIDUE;
			}
			else
			{
				throw VTXException(
					"Property path \"{}\" has {} values, the system has {} atoms and {} residues",
					path,
					valueCount,
					atomCount,
					residueCount
				);
			}

			const std::string name = Util::Json::getLastKey( fieldPath );

			Set().execute(
				p_system,
				name.empty() ? "property" : name,
				scope,
				Helper::Property::readValues( document, fieldPath, detection.types.front() )
			);
		}
	}

	void Set::execute(
		const Entity					  p_system,
		const std::string_view			  p_name,
		const Core::Struct::E_SYSTEM_ITEM p_scope,
		App::System::PropertyValues		  p_values
	)
	{
		if ( p_scope != Core::Struct::E_SYSTEM_ITEM::ATOM && p_scope != Core::Struct::E_SYSTEM_ITEM::RESIDUE )
		{
			throw VTXException( "Unsupported scope for property \"{}\"", p_name );
		}

		const Core::Struct::Topology & topology = REG().get<Core::Struct::Topology>( p_system );
		const bool					   atoms	= p_scope == Core::Struct::E_SYSTEM_ITEM::ATOM;
		const size_t originalCount				= atoms ? topology.getAtomCount() : topology.getOriginalResidueCount();
		const size_t count						= atoms ? topology.getAtomCount() : topology.getResidueCount();
		const std::optional<std::vector<Index>> & indexesFromOriginal
			= atoms ? topology.atomIndexesFromOriginal : topology.residueIndexesFromOriginal;

		std::visit(
			[ & ]( auto & p_source )
			{
				if ( p_source.size() != originalCount )
				{
					throw VTXException(
						"Property \"{}\" has {} values, {} expected", p_name, p_source.size(), originalCount
					);
				}

				if ( not indexesFromOriginal )
				{
					return;
				}

				std::remove_cvref_t<decltype( p_source )> target( count );
				for ( size_t originalIndex = 0; originalIndex < p_source.size(); ++originalIndex )
				{
					const Index index = ( *indexesFromOriginal )[ originalIndex ];
					if ( index != INVALID_INDEX )
					{
						target[ index ] = std::move( p_source[ originalIndex ] );
					}
				}
				p_source = std::move( target );
			},
			p_values
		);

		if ( not REG().all_of<App::System::Property>( p_system ) )
		{
			REG().emplace<App::System::Property>( p_system );
		}
		REG().patch<App::System::Property>(
			p_system,
			[ & ]( App::System::Property & p_property )
			{ ( atoms ? p_property.atoms : p_property.residues )[ std::string( p_name ) ] = std::move( p_values ); }
		);
	}

	void SetValue::execute(
		const Entity					   p_system,
		const Core::Struct::E_SYSTEM_ITEM  p_scope,
		const Index						   p_index,
		const std::string_view			   p_name,
		const App::System::PropertyValue & p_value
	)
	{
		if ( p_scope != Core::Struct::E_SYSTEM_ITEM::ATOM && p_scope != Core::Struct::E_SYSTEM_ITEM::RESIDUE )
		{
			throw VTXException( "Unsupported scope for property \"{}\"", p_name );
		}

		auto * const property = REG().try_get<App::System::Property>( p_system );
		if ( property == nullptr )
		{
			throw VTXException( "System has no property" );
		}

		auto &	   properties = p_scope == Core::Struct::E_SYSTEM_ITEM::ATOM ? property->atoms : property->residues;
		const auto it		  = properties.find( std::string( p_name ) );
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

				Value value = convertValue<Value>( p_value );
				REG().patch<App::System::Property>(
					p_system, [ & ]( App::System::Property & ) { p_values[ p_index ] = std::move( value ); }
				);
			},
			it->second
		);
	}
} // namespace VTX::App::Action::Property
