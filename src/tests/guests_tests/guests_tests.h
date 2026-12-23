#pragma once
#include "tests/suite/suite.h"
#include "content/guests/bringing/bringing.h"
#include "content/guests/crates/crates.h"
#include "world/world/world.h"

#define GUESTS_TESTS_DAMAGED 1500
#define GUESTS_TESTS_HEAD "%YAML 1.1\n%TAG !u! tag:unity3d.com,2011:\n"

namespace tests {

	struct guests_bench {

		stock::text root;
		stock::text project;
		stock::text game;

		~guests_bench ( );

	};

	bool guests_make ( guests_bench& bench, check& report );

	void guests_file ( const guests_bench& bench, const char* path, const char* id, const char* letters );

	bool guests_open ( const stock::text& path, world::world& out, check& report );

	world::entity guests_named ( const world::world& in, const char* name );

	bool guests_at ( const world::world& in, const char* name, double x, double y, double z );

	stock::text guests_read ( const stock::text& path );

	void guests_crate_file ( stock::list < uint8_t >& to, const char* key, const char* name, const uint8_t* bytes, int32_t size );

	void guests_crate ( const guests_bench& bench, stock::list < uint8_t >& out );

	bool guests_crate_save ( const guests_bench& bench, const char* name, const stock::list < uint8_t >& whole );

	void guests_text_is_read ( check& report );

	void guests_text_says_where_it_is_wrong ( check& report );

	void guests_scene_comes_over ( check& report );

	void guests_prefabs_keep_their_changes ( check& report );

	void guests_models_stand_where_they_stood ( check& report );

	void guests_scripts_are_listed ( check& report );

	void guests_come_twice_without_harm ( check& report );

	void guests_survive_damage ( check& report );

	void guests_packages_are_opened ( check& report );

	void guests_packages_keep_to_their_folder ( check& report );

	void guests_packages_survive_damage ( check& report );

	void guests_tests ( suite& into );

}