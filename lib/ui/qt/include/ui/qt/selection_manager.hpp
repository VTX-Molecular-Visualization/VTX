#pragma once

#include <QAbstractItemView>
#include <QItemSelectionModel>
#include <QObject>
#include <app/action/selection.hpp>
#include <app/ecs.hpp>
#include <app/preset/color_layout.hpp>
#include <app/preset/graphics_config.hpp>
#include <app/preset/representation.hpp>
#include <app/services.hpp>
#include <core/struct/topology.hpp>
#include <util/action_manager.hpp>
#include <util/type_traits.hpp>
#include <util/types.hpp>

namespace VTX::UI::QT
{
	/**
	 * @brief Group of item that can be selected together.
	 */
	enum struct E_SELECTION_GROUP : uint8_t
	{
		GRAPHICS_CONFIG,
		COLOR_LAYOUT,
		REPRESENTATION,
		CAMERA,
		SCRIPT,
		MESH
	};

	namespace Detail
	{
		template<typename P>
		consteval E_SELECTION_GROUP unsupportedSelectionGroup()
		{
			static_assert( always_false_t<P>, "Unsupported preset type." );
			return E_SELECTION_GROUP::GRAPHICS_CONFIG;
		}
	} // namespace Detail

	/**
	 * @brief Selection group of a preset type.
	 */
	template<typename P>
	inline constexpr E_SELECTION_GROUP SELECTION_GROUP = Detail::unsupportedSelectionGroup<P>();

	template<>
	inline constexpr E_SELECTION_GROUP SELECTION_GROUP<App::Preset::GraphicsConfig>
		= E_SELECTION_GROUP::GRAPHICS_CONFIG;

	template<>
	inline constexpr E_SELECTION_GROUP SELECTION_GROUP<App::Preset::ColorLayout> = E_SELECTION_GROUP::COLOR_LAYOUT;

	template<>
	inline constexpr E_SELECTION_GROUP SELECTION_GROUP<App::Preset::Representation> = E_SELECTION_GROUP::REPRESENTATION;

	/**
	 * @brief QSelectionModel manager.
	 */
	class SelectionManager : public QObject
	{
		Q_OBJECT

	  public:
		/**
		 * @brief Current selection state.
		 */
		/*
		struct Current
		{
			E_SELECTION_GROUP group;
			QModelIndex &	  index;
		};
		*/

		/**
		 * @brief Constructor.
		 */
		SelectionManager( QObject * p_parent ) : QObject( p_parent ) {}

		/**
		 * @brief Add a view to the manager.
		 */
		void add( QItemSelectionModel *, E_SELECTION_GROUP );

		/**
		 * @brief Clear all selection.
		 */
		void clear();

		/**
		 * @brief Clear the application system selection from the UI.
		 */
		void clearSystem();

		/**
		 * @brief Clear selection of a group.
		 */
		void clear( E_SELECTION_GROUP );

		/**
		 * @brief Clear selection of all group except the given one.
		 */
		void clearBut( E_SELECTION_GROUP );

		/**
		 * @brief Select the preset item in the views of a group.
		 */
		void selectPreset( E_SELECTION_GROUP, Entity );

		/**
		 * @brief Select item.
		 */
		void select(
			const Entity						 p_ent,
			const Core::Struct::E_SYSTEM_ITEM	 p_item,
			const Core::Struct::IndexRangeList & p_ranges,
			const bool							 p_selected = true,
			const bool							 p_append	= false
		)
		{
			using namespace App::Action;

			clear();

			if ( not p_append )
			{
				App::ACTION().execute<App::Action::Selection::Clear>( p_ent, Selection::Clear::E_MODE::OTHERS );
			}

			App::ACTION().execute<App::Action::Selection::SetSelected>( p_ent, p_item, p_ranges, p_selected, p_append );
		}

		/**
		 * @brief Pick item at position and add it to the selection.
		 */
		void pick( const Vec2i &, bool );

		/**
		 * @brief Get current selection.
		 */
		// inline const std::optional<Current> & getCurrent() const { return _current; }

	  signals:
		/**
		 * @brief UI selection changed signal. Empty selection means no item is selected in the group.

		 */
		void selectionChanged( E_SELECTION_GROUP, const QItemSelection & p_selection );

	  private:
		/**
		 * @brief Grouped selection models.
		 */
		std::unordered_map<E_SELECTION_GROUP, std::vector<QItemSelectionModel *>> _views;

		/**
		 * @brief Current selection.
		 */
		// std::optional<Current> _current;
	};
} // namespace VTX::UI::QT
