#pragma once

#include "world/layouts/own/own.h"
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
		ROWS_FIELD ( lathe::net_input, axes ),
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
	inline constexpr field_row rows_fields < lathe::input_past > [ ] = {

		ROWS_FIELD ( lathe::input_past, count ),
		ROWS_FIELD ( lathe::input_past, marks )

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
		ROWS_FIELD ( lathe::network, wrong_guesses ),
		ROWS_FIELD ( lathe::network, joining ),
		ROWS_FIELD ( lathe::network, watching ),
		ROWS_FIELD ( lathe::network, spare, .spare = true ),
		ROWS_FIELD ( lathe::network, ended ),
		ROWS_FIELD ( lathe::network, level_files ),
		ROWS_FIELD ( lathe::network, level_bytes ),
		ROWS_FIELD ( lathe::network, level_got ),
		ROWS_FIELD ( lathe::network, lobby ),
		ROWS_FIELD ( lathe::network, waiting )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::net_peer > [ ] = {

		ROWS_FIELD ( lathe::net_peer, slot ),
		ROWS_FIELD ( lathe::net_peer, joined ),
		ROWS_FIELD ( lathe::net_peer, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::guess_answer > [ ] = {

		ROWS_FIELD ( lathe::guess_answer, guess ),
		ROWS_FIELD ( lathe::guess_answer, right ),
		ROWS_FIELD ( lathe::guess_answer, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::net_sight > [ ] = {

		ROWS_FIELD ( lathe::net_sight, team, .tip = "Players of the same team are always sent to each other; -1 is on no team" ),
		ROWS_FIELD ( lathe::net_sight, speed, .most = 1000.0, .tip = "The fastest it runs, in meters a second" ),
		ROWS_FIELD ( lathe::net_sight, climb, .most = 1000.0, .tip = "The fastest it rises, in meters a second" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::net_wall > [ ] = {

		ROWS_FIELD ( lathe::net_wall, size, .tip = "The box that blocks sight; 0 uses its collider_3d" ),
		ROWS_FIELD ( lathe::net_wall, center, .tip = "The middle of that box, in the entity's own space" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::net_ahead > [ ] = {

		ROWS_FIELD ( lathe::net_ahead, reach, .least = 0.0, .most = 1000.0, .tip = "While a player is within this many meters, that player's own computer moves it at once and is put right by the server" ),
		ROWS_FIELD ( lathe::net_ahead, velocity, .step = 0.001f, .tip = "Set each tick from the body, for the players who move it at once" ),
		ROWS_FIELD ( lathe::net_ahead, angular_velocity, .step = 0.001f, .tip = "Set each tick from the body, for the players who move it at once" ),
		ROWS_FIELD ( lathe::net_ahead, asleep, .tip = "Set each tick from the body, for the players who move it at once" ),
		ROWS_FIELD ( lathe::net_ahead, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::net_soft > [ ] = {

		ROWS_FIELD ( lathe::net_soft, every, .least = 0.0, .most = 10.0, .tip = "The shortest time between two shapes the server sends, in seconds" ),
		ROWS_FIELD ( lathe::net_soft, most, .least = 0.0, .most = 100000.0, .tip = "The most it may cost each player, in kilobytes a second; the server then sends less often, 0 sets no limit" ),
		ROWS_FIELD ( lathe::net_soft, close, .least = 0.0, .most = 10.0, .tip = "The time in which a player's computer closes half the difference, in seconds; 0 closes it at once" ),
		ROWS_FIELD ( lathe::net_soft, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::net_lent > [ ] = {

		ROWS_FIELD ( lathe::net_lent, slot, .tip = "The player whose computer moves it; -1 is the server" ),
		ROWS_FIELD ( lathe::net_lent, speed, .replicate = TYPES_REPLICATE_OFF, .most = 100000.0, .tip = "The fastest that player may move it, in units a second; faster ends the loan, 0 allows any speed" )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::net_away > [ ] = {

		ROWS_FIELD ( lathe::net_away, slot ),
		ROWS_FIELD ( lathe::net_away, away ),
		ROWS_FIELD ( lathe::net_away, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::net_odd > [ ] = {

		ROWS_FIELD ( lathe::net_odd, slot ),
		ROWS_FIELD ( lathe::net_odd, kind ),
		ROWS_FIELD ( lathe::net_odd, action ),
		ROWS_FIELD ( lathe::net_odd, milliseconds ),
		ROWS_FIELD ( lathe::net_odd, spread )

	};

	template < >
	inline constexpr field_row rows_fields < own_net_part > [ ] = {

		ROWS_FIELD ( own_net_part, id ),
		ROWS_FIELD ( own_net_part, whole )

	};

	template < >
	inline constexpr field_row rows_fields < own_open_scene > [ ] = {

		ROWS_FIELD ( own_open_scene, name ),
		ROWS_FIELD ( own_open_scene, changes ),
		ROWS_FIELD ( own_open_scene, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < own_beside > [ ] = {

		ROWS_FIELD ( own_beside, names ),
		ROWS_FIELD ( own_beside, placed ),
		ROWS_FIELD ( own_beside, pace ),
		ROWS_FIELD ( own_beside, opened ),
		ROWS_FIELD ( own_beside, changes ),
		ROWS_FIELD ( own_beside, mirrored ),
		ROWS_FIELD ( own_beside, regions ),
		ROWS_FIELD ( own_beside, spare, .spare = true )

	};

}