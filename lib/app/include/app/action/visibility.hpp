#pragma once

#include "app/ecs.hpp"
#include "app/helper/system.hpp"
#include "app/system/selection.hpp"
#include "app/system/visibility.hpp"
#include <core/struct/topology.hpp>
#include <util/chrono.hpp>
#include <util/type_traits.hpp>
#include <util/types.hpp>
#include <utility>

namespace VTX::App::Action::Visibility
{
	void patchVisibility( Entity p_ent, Util::Math::BitSet p_atoms );

	struct SetVisibleAll
	{
		void execute( bool p_visible );
	};

	/**
	 * @brief Set item visibility.
	 */
	struct SetVisible
	{
		void execute( Entity							   p_ent,
					  Core::Struct::E_SYSTEM_ITEM		   p_item,
					  const Core::Struct::IndexRangeList & p_ranges	 = {},
					  bool								   p_visible = true );
	};

	struct SetVisibleSelected
	{
		void execute( bool p_visible = true );
	};

} // namespace VTX::App::Action::Visibility
