#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr field_row rows_fields < lathe::net_entity > [ ] = {

		ROWS_FIELD ( lathe::net_entity, id ),
		ROWS_FIELD ( lathe::net_entity, owner ),
		ROWS_FIELD ( lathe::net_entity, priority, .replicate = TYPES_REPLICATE_OFF ),
		ROWS_FIELD ( lathe::net_entity, distance, .replicate = TYPES_REPLICATE_OFF )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::net_input > [ ] = {

		ROWS_FIELD ( lathe::net_input, move ),
		ROWS_FIELD ( lathe::net_input, look ),
		ROWS_FIELD ( lathe::net_input, buttons ),
		ROWS_FIELD ( lathe::net_input, pressed ),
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
		ROWS_FIELD ( lathe::network, corrections )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::net_peer > [ ] = {

		ROWS_FIELD ( lathe::net_peer, slot ),
		ROWS_FIELD ( lathe::net_peer, joined )

	};

}