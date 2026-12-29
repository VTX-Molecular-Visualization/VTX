#pragma once

#include "app/helper/aabb.hpp"
#include "app/python_binding/topology/actions.hpp"
#include <optional>
#include <pybind11/pybind11.h>

namespace VTX::App::PythonBinding::Topology
{
	/**
	 * @brief Make a handle from an entity and an index.
	 */
	template<typename T>
	T makeHandle( const Entity p_entity, const Index p_index )
	{ return { p_entity, p_index }; }

	/**
	 * @brief Get index at a specific position in a RangeList.
	 */
	inline Index getValueAt( const RangeList & p_ranges, const size_t p_index )
	{
		size_t current = 0;

		for ( const Index value : p_ranges )
		{
			if ( current == p_index )
			{
				return value;
			}
			++current;
		}

		throw pybind11::index_error( "Index out of bounds" );
	}

	/**
	 * @brief Resolve a python index.
	 */
	inline size_t resolveIndex( const pybind11::ssize_t p_index, const size_t p_size )
	{
		// Python can use negative indices to access elements from the end of a collection.
		const pybind11::ssize_t signedSize = static_cast<pybind11::ssize_t>( p_size );
		const pybind11::ssize_t index	   = p_index < 0 ? signedSize + p_index : p_index;

		if ( index < 0 || index >= signedSize )
		{
			throw pybind11::index_error( "Index out of bounds" );
		}

		return static_cast<size_t>( index );
	}

	/**
	 * @brief Slice a RangeList using a python slice.
	 */
	inline RangeList sliceRanges( const RangeList & p_ranges, const pybind11::slice & p_slice )
	{
		{
			pybind11::ssize_t start = 0;
			pybind11::ssize_t stop	= 0;
			pybind11::ssize_t step	= 0;
			pybind11::ssize_t count = 0;

			if ( not p_slice.compute( p_ranges.size(), &start, &stop, &step, &count ) )
			{
				throw pybind11::error_already_set();
			}
			if ( step < 0 )
			{
				throw pybind11::index_error( "Negative step indexing not supported" );
			}
		}

		size_t start = 0;
		size_t stop	 = 0;
		size_t step	 = 0;
		size_t count = 0;

		if ( not p_slice.compute( p_ranges.size(), &start, &stop, &step, &count ) )
		{
			throw pybind11::error_already_set();
		}

		// Fast path for simple slices.
		if ( step == 1 && p_ranges.rangeCount() == 1 )
		{
			return RangeList( p_ranges.rangeBegin()->subRange(
				static_cast<Range::Count>( start ), static_cast<Range::Count>( count )
			) );
		}

		// Rebuild RangeList from the slice.
		RangeList result;
		size_t	  position = start;

		for ( size_t i = 0; i < count; ++i )
		{
			result.addValue( getValueAt( p_ranges, position ) );
			position += step;
		}

		return result;
	}

	/**
	 * @brief Bind a collection of handles.
	 */
	template<typename T>
	pybind11::class_<Collection<T>> bindCollection(
		pybind11::module_ &				p_module,
		const char * const				p_name,
		const char * const				p_doc,
		const std::optional<SystemItem> p_item = std::nullopt
	)
	{
		namespace py		 = pybind11;
		using CollectionType = Collection<T>;

		auto cls = py::class_<CollectionType>( p_module, p_name, p_doc, py::module_local() );

		cls.def( "__len__", []( const CollectionType & p_collection ) { return p_collection.ranges.size(); } )
			.def_property_readonly(
				"aabb",
				synchronized(
					[ p_item ]( const CollectionType & p_collection )
					{
						getTopology( p_collection.entity );
						return p_item ? Helper::AABB::get( p_collection.entity, *p_item, p_collection.ranges )
									  : Helper::AABB::getBonds( p_collection.entity, p_collection.ranges );
					}
				),
				"Axis-aligned bounding box."
			)
			.def(
				"__iter__",
				[]( const CollectionType & p_collection )
				{
					py::list handles;

					for ( const Index index : p_collection.ranges )
					{
						handles.append( makeHandle<T>( p_collection.entity, index ) );
					}

					return py::iter( handles );
				}
			)
			.def(
				"__getitem__",
				[]( const CollectionType & p_collection, const py::ssize_t p_index )
				{
					const size_t index = resolveIndex( p_index, p_collection.ranges.size() );
					return makeHandle<T>( p_collection.entity, getValueAt( p_collection.ranges, index ) );
				},
				py::arg( "index" )
			)
			.def(
				"__getitem__",
				[]( const CollectionType & p_collection, const py::slice & p_slice )
				{ return CollectionType { p_collection.entity, sliceRanges( p_collection.ranges, p_slice ) }; },
				py::arg( "slice" )
			);

		if ( p_item )
		{
			cls.def(
				   "setVisible",
				   [ p_item ]( const CollectionType & p_collection, const bool p_visible )
				   { setVisible( p_collection.entity, *p_item, p_collection.ranges, p_visible ); },
				   "Show or hide all items.",
				   py::arg( "visible" ) = true
			)
				.def(
					"setSelected",
					[ p_item ]( const CollectionType & p_collection, const bool p_selected, const bool p_append )
					{ setSelected( p_collection.entity, *p_item, p_collection.ranges, p_selected, p_append ); },
					"Select or deselect all items. Selecting without append clears the rest of the system selection.",
					py::arg( "selected" ) = true,
					py::arg( "append" )	  = false
				);

			bindStyle(
				cls,
				[ p_item ]( const CollectionType & p_collection )
				{ return Target { p_collection.entity, *p_item, p_collection.ranges }; }
			);
		}

		return cls;
	}
} // namespace VTX::App::PythonBinding::Topology
