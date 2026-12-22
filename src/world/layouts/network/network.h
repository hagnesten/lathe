#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr field_row rows_fields < lathe::net_entity > [ ] = {

		ROWS_FIELD ( lathe::net_entity, id, .tip = "The entity's network id, given by the server" ),
		ROWS_FIELD ( lathe::net_entity, owner, .tip = "The slot of the client that controls it; -1 is the server" ),
		ROWS_FIELD ( lathe::net_entity, priority, .replicate = TYPES_REPLICATE_OFF, .tip = "How much more often than others it is sent when a snapshot is full" ),
		ROWS_FIELD ( lathe::net_entity, distance, .replicate = TYPES_REPLICATE_OFF, .tip = "How far from a client's own entity it is still sent; 0 uses the server's setting" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::net_input > [ ] = {

		ROWS_FIELD ( lathe::net_input, move ),
		ROWS_FIELD ( lathe::net_input, look ),
		ROWS_FIELD ( lathe::net_input, buttons ),
		ROWS_FIELD ( lathe::net_input, pressed ),
		ROWS_FIELD ( lathe::net_input, aim ),
		ROWS_FIELD ( lathe::net_input, start_move ),
		ROWS_FIELD ( lathe::net_input, start_aim ),
		ROWS_FIELD ( lathe::net_input, start_buttons ),
		ROWS_FIELD ( lathe::net_input, lost ),
		ROWS_FIELD ( lathe::net_input, event_count ),
		ROWS_FIELD ( lathe::net_input, events )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::network > [ ] = {

		ROWS_FIELD ( lathe::network, slot ),
		ROWS_FIELD ( lathe::network, role ),
		ROWS_FIELD ( lathe::network, server_tick ),
		ROWS_FIELD ( lathe::network, rtt ),
		ROWS_FIELD ( lathe::network, delay ),
		ROWS_FIELD ( lathe::network, clients ),
		ROWS_FIELD ( lathe::network, corrections ),
		ROWS_FIELD ( lathe::network, guesses ),
		ROWS_FIELD ( lathe::network, wrong_guesses )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::net_peer > [ ] = {

		ROWS_FIELD ( lathe::net_peer, slot ),
		ROWS_FIELD ( lathe::net_peer, joined )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::guess_answer > [ ] = {

		ROWS_FIELD ( lathe::guess_answer, guess ),
		ROWS_FIELD ( lathe::guess_answer, right )

	};

}