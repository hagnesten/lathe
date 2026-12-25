#pragma once

#include "play/enrolling/enrolling.h"
#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "tests/suite/suite.h"
#include "world/world/world.h"

#define ENROLLING_FILE "data/weapons.csv"
#define ENROLLING_SIZE 80

namespace tests {

	struct enrolled_weapon {

		const char* title;
		float damage;
		int8_t level;
		bool rare;
		uint16_t shots [ 3 ];
		float tint [ 4 ];
		float offset [ 3 ];
		int32_t element;
		uint64_t icon;
		uint64_t serial;
		double weight;

	};

	bool enrolling_type ( world::world& in, stock::text& why );

	bool enrolling_add ( world::world& in, stock::text& why );

	const world::roster* enrolling_put ( world::world& in, const stock::text& root, const char* words, stock::text& said, bool& fine );

	void enrolling_fills_every_kind_of_field ( check& report );

	void enrolling_fills_curves ( check& report );

	void enrolling_says_what_is_wrong_and_keeps_the_rows ( check& report );

	void enrolling_shares_rows_between_worlds ( check& report );

	stock::text enrolling_said ( const stock::list < play::enroll_note >& notes );

	void objects_are_read_from_a_folder ( check& report );

	void objects_say_what_is_wrong ( check& report );

	void enrolling_reaches_a_shipped_game ( check& report );

	void enrolling_tests ( suite& into );

}