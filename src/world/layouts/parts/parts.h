#pragma once

#include "world/layouts/rows/rows.h"

namespace world {

	template < >
	inline constexpr const char* rows_words < lathe::effect_how > [ ] = { "mark", "add", "times", "flow" };

	template < >
	inline constexpr const char* rows_words < lathe::ability_state > [ ] = { "ready", "begins", "casts", "strikes", "lasts" };

	template < >
	inline constexpr const char* rows_words < lathe::quest_state > [ ] = { "none", "open", "ready", "done", "failed" };

	template < >
	inline constexpr field_row rows_fields < lathe::bag_slot > [ ] = {

		ROWS_FIELD ( lathe::bag_slot, what ),
		ROWS_FIELD ( lathe::bag_slot, count ),
		ROWS_FIELD ( lathe::bag_slot, worn ),
		ROWS_FIELD ( lathe::bag_slot, mark )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::bag > [ ] = {

		ROWS_FIELD ( lathe::bag, size, .least = 0.0, .most = 40.0, .tip = "How many slots it has, up to 40" ),
		ROWS_FIELD ( lathe::bag, held, .tip = "The slot that is in hand, for the game to use" ),
		ROWS_FIELD ( lathe::bag, slots )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::pickup > [ ] = {

		ROWS_FIELD ( lathe::pickup, item, .tip = "The name of the item, as the game's table of items has it" ),
		ROWS_FIELD ( lathe::pickup, count, .least = 0.0, .tip = "How many there are" ),
		ROWS_FIELD ( lathe::pickup, stack, .least = 1.0, .tip = "How many of it fit in one slot of a bag" ),
		ROWS_FIELD ( lathe::pickup, again, .least = 0.0, .tip = "Seconds until it is there again; 0 removes the entity when it was picked up" ),
		ROWS_FIELD ( lathe::pickup, left ),
		ROWS_FIELD ( lathe::pickup, touch, .tip = "On goes into the bag of whoever touches it; off waits for the game" ),
		ROWS_FIELD ( lathe::pickup, spare, .spare = true )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::stat > [ ] = {

		ROWS_FIELD ( lathe::stat, what ),
		ROWS_FIELD ( lathe::stat, now ),
		ROWS_FIELD ( lathe::stat, most ),
		ROWS_FIELD ( lathe::stat, gain ),
		ROWS_FIELD ( lathe::stat, rest ),
		ROWS_FIELD ( lathe::stat, wait )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::stats > [ ] = {

		ROWS_FIELD ( lathe::stats, list )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::effect > [ ] = {

		ROWS_FIELD ( lathe::effect, name ),
		ROWS_FIELD ( lathe::effect, what ),
		ROWS_FIELD ( lathe::effect, how, .names = rows_names < lathe::effect_how > ( ) ),
		ROWS_FIELD ( lathe::effect, amount ),
		ROWS_FIELD ( lathe::effect, left ),
		ROWS_FIELD ( lathe::effect, every ),
		ROWS_FIELD ( lathe::effect, next ),
		ROWS_FIELD ( lathe::effect, count )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::effects > [ ] = {

		ROWS_FIELD ( lathe::effects, list )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::ability > [ ] = {

		ROWS_FIELD ( lathe::ability, what ),
		ROWS_FIELD ( lathe::ability, state, .names = rows_names < lathe::ability_state > ( ) ),
		ROWS_FIELD ( lathe::ability, time ),
		ROWS_FIELD ( lathe::ability, cast ),
		ROWS_FIELD ( lathe::ability, lasts ),
		ROWS_FIELD ( lathe::ability, rest ),
		ROWS_FIELD ( lathe::ability, left ),
		ROWS_FIELD ( lathe::ability, used )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::abilities > [ ] = {

		ROWS_FIELD ( lathe::abilities, list )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::facts > [ ] = {

		ROWS_FIELD ( lathe::facts, keys ),
		ROWS_FIELD ( lathe::facts, values )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::quest > [ ] = {

		ROWS_FIELD ( lathe::quest, what ),
		ROWS_FIELD ( lathe::quest, state, .names = rows_names < lathe::quest_state > ( ) ),
		ROWS_FIELD ( lathe::quest, left ),
		ROWS_FIELD ( lathe::quest, hands_in ),
		ROWS_FIELD ( lathe::quest, spare, .spare = true ),
		ROWS_FIELD ( lathe::quest, words ),
		ROWS_FIELD ( lathe::quest, goals ),
		ROWS_FIELD ( lathe::quest, counts )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::quests > [ ] = {

		ROWS_FIELD ( lathe::quests, own, .tip = "On counts only the words this entity sent itself; off counts everybody's" ),
		ROWS_FIELD ( lathe::quests, spare, .spare = true ),
		ROWS_FIELD ( lathe::quests, shown ),
		ROWS_FIELD ( lathe::quests, list )

	};

	template < >
	inline constexpr field_row rows_fields < lathe::talk > [ ] = {

		ROWS_FIELD ( lathe::talk, line ),
		ROWS_FIELD ( lathe::talk, word ),
		ROWS_FIELD ( lathe::talk, time ),
		ROWS_FIELD ( lathe::talk, spare, .spare = true ),
		ROWS_FIELD ( lathe::talk, other )

	};

}