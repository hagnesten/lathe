#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "workshop/actions/actions.h"
#include "workshop/naming/naming.h"
#include "stock/containers/sorting/sorting.h"
#include "play/readout/readout.h"
#include "play/session/session.h"

#define GAUGING_LAYERS 7
#define GAUGING_ROWS 200

namespace workshop {

	enum class gauging_page : uint8_t {

		BODIES,
		CONTACTS,
		JOINTS

	};

	enum class gauging_order : uint8_t {

		NAME,
		FORCE,
		SPEED,
		MASS,
		TOUCHING,
		GROUP,
		DEPTH,
		TORQUE

	};

	inline constexpr const char* gauging_pages [ ] = { "bodies", "contacts", "joints" };
	inline constexpr const char* gauging_orders [ ] = { "name", "force", "speed", "mass", "touching", "group", "depth", "torque" };
	inline constexpr const char* gauging_layers [ GAUGING_LAYERS ] = { "shapes", "groups", "contacts", "speeds", "centers", "joints", "boxes" };

	struct gauging_state {

		uint32_t drawn = 0;
		gauging_page page = gauging_page::BODIES;
		gauging_order order = gauging_order::FORCE;
		bool down = true;
		bool only = false;
		uint32_t folded = 0;

	};

	void gauging_register ( action_registry& registry );

	template < typename type, typename rule >
	void gauging_drop ( stock::list < type >& rows, const rule& dropped ) {

		int32_t kept = 0;

		for ( int32_t i = 0; i < rows.count ( ); i++ )
			if ( !dropped ( rows [ i ] ) )
				rows [ kept++ ] = rows [ i ];

		rows.resize ( kept );

	}

	void gauging_order_rows ( const world::world& in, play::readout& of, gauging_order by, bool down );

	void gauging_keep ( play::readout& of, world::entity one );

	double gauging_step ( const play::play_state& of );

	double gauging_value ( const play::readout_body& one, gauging_order by );

	double gauging_value ( const play::readout_contact& one, gauging_order by );

	double gauging_value ( const play::readout_joint& one, gauging_order by );

	world::entity gauging_first ( const play::readout_body& one );

	world::entity gauging_first ( const play::readout_contact& one );

	world::entity gauging_first ( const play::readout_joint& one );

	template < typename type >
	void gauging_sort_rows ( const world::world& in, stock::list < type >& rows, gauging_order by, bool down ) {

		stock::sort_stable ( rows, [ & ] ( const type& a, const type& b ) {

			if ( by == gauging_order::NAME ) {

				stock::text first = naming_title ( in, gauging_first ( a ) );
				stock::text second = naming_title ( in, gauging_first ( b ) );

				return down ? second < first : first < second;

			}

			double first = gauging_value ( a, by );
			double second = gauging_value ( b, by );

			return down ? first > second : first < second;

		} );

	}

	const char* gauging_kind ( const play::readout_body& one );

	void gauging_counts ( const play::readout& of, stock::writer& out );

	bool gauging_show ( action_context& at, const action_values& given, action_result& out );

	bool gauging_draw ( action_context& at, const action_values& given, action_result& out );

	bool gauging_read ( action_context& at, const action_values& given, action_result& out );

}