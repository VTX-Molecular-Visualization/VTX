#pragma once

#include <QBoxLayout>
#include <QColor>
#include <QLocale>
#include <QObject>
#include <QString>
#include <QtGlobal>
#include <concepts>
#include <core/struct/property.hpp>
#include <core/struct/topology.hpp>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <util/color/rgba.hpp>
#include <util/filesystem.hpp>
#include <utility>

class QAction;
class QPushButton;

namespace VTX::UI::QT::Helper
{
	/**
	 * @brief Center a widget in a given rectangle.
	 */
	void centerWidget( QWidget &, const QRect & );

	/**
	 * @brief Conversion between QColor and Rgba
	 */
	VTX::Util::Color::Rgba fromQColor( const QColor & );
	QColor				   toQColor( const VTX::Util::Color::Rgba & );

	/**
	 * @brief Duplicate a script and select the copy.
	 */
	void duplicateScript( const FilePath & );

	/**
	 * @brief Handle different file types.
	 */
	void openFile( const FilePath & );

	/**
	 * @brief Label of a molecule (set of atoms), by priority:
	 * 1 - single residue: "Residue [residue name] (# atoms)"
	 * 2 - otherwise: "[category of first atom] (# atoms)"
	 */
	QString moleculeLabel( const Core::Struct::Topology &, const Core::Struct::IndexRangeList & );

	/**
	 * @brief Format number with current locale.
	 */
	template<typename T>
	QString formatNumber( const T p_value, const char p_format = 'g', const int p_precision = 6 )
	{
		using Value = std::remove_cv_t<T>;

		static_assert(
			std::is_arithmetic_v<Value> && not std::is_same_v<Value, bool>, "formatNumber expects a numeric value"
		);

		if constexpr ( std::is_floating_point_v<Value> )
		{
			return QLocale().toString( static_cast<double>( p_value ), p_format, p_precision );
		}
		else if constexpr ( std::is_signed_v<Value> )
		{
			return QLocale().toString( static_cast<qlonglong>( p_value ) );
		}
		else
		{
			return QLocale().toString( static_cast<qulonglong>( p_value ) );
		}
	}

	/**
	 * @brief Convert a property value to a QString.
	 */
	QString toQString( const Core::Struct::PropertyValue & );

	/**
	 * @brief Convert a QString to a property value.
	 */
	std::optional<Core::Struct::PropertyValue> toPropertyValue( const QString &, const Core::Struct::PropertyValue & );

	/**
	 * @brief Create a push button from custom action.
	 */
	QPushButton * makeActionButton( QAction &, QWidget * );

	/**
	 * @brief QObject factory, returning a non-owning pointer.
	 */
	template<typename T, typename... Args>
		requires std::derived_from<T, QObject>
	T * makeQObject( Args &&... p_args )
	{
		auto object = std::make_unique<T>( std::forward<Args>( p_args )... );

		if ( object->QObject::parent() == nullptr )
		{
			throw std::logic_error( "makeQObject: object has no parent" );
		}

		// Qt parent now owns the object.
		return object.release();
	}

	template<typename T, typename... Args>
		requires std::derived_from<T, QLayout>
	T * makeChildLayout( QBoxLayout & p_parent, Args &&... p_args )
	{
		auto layout = std::make_unique<T>( std::forward<Args>( p_args )... );

		p_parent.addLayout( layout.get() );

		// Qt parent now owns the object.
		return layout.release();
	}

} // namespace VTX::UI::QT::Helper
