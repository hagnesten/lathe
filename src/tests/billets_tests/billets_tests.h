#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/packs/writing/writing.h"

#define BILLETS_ROUNDS 300

namespace tests {

	struct billets_bench {

		stock::text root;
		stock::text game;
		stock::list < content::billet_source > files;

		~billets_bench ( );

	};

	bool billets_make ( billets_bench& bench, check& report );

	void billets_put ( billets_bench& bench, const char* path, const stock::list < uint8_t >& bytes );

	void billets_take_out ( billets_bench& bench, const char* path );

	bool billets_holds ( const content::billet& in, const char* path, const stock::list < uint8_t >& wanted );

	void billets_give_back_every_file ( check& report );

	void billets_come_out_the_same_every_time ( check& report );

	void billets_patch_holds_only_what_changed ( check& report );

	void billets_mounted_stand_in_for_files ( check& report );

	void billets_refuse_damage ( check& report );

	void billets_tests ( suite& into );

}