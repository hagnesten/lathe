#pragma once

#include "tests/suite/suite.h"
#include "tests/online_tests/online_tests.h"

#define LEVEL_TEST_BLOB 700000
#define LEVEL_TEST_SCENE 54

namespace tests {

	struct level_bench {

		online_bench at;
		stock::text root;

		bool open ( check& report );

		~level_bench ( );

		void ask ( lathe::online_act act, const stock::text& address, const char* level );

		lathe::network network ( ) const;

	};

	bool level_load ( void* given, const stock::text& scene, stock::list < uint8_t >& world, stock::text& why );

	bool level_write ( const stock::text& root, const char* path, const stock::list < uint8_t >& bytes );

	void level_arena ( const stock::text& root );

	void a_level_the_player_lacks_is_fetched_and_played ( check& report );

	void a_level_that_differs_from_the_games_own_is_refused ( check& report );

	void a_level_cannot_name_files_outside_its_folder ( check& report );

	void damaged_level_messages_do_no_harm ( check& report );

	void level_tests ( suite& into );

}