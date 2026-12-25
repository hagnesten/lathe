#pragma once

#include "tests/prediction_tests/prediction_tests.h"
#include "net/replication/volumes/volumes.h"

namespace tests {

	struct craters_heard {

		int64_t told = 0;
		int64_t cells = 0;

	};

	struct craters_player {

		world::world in;
		world::schedule plan;
		net::client_side player;
		craters_heard heard;

		bool open ( prediction_bench& match, uint64_t seed, bool watching );

	};

	struct craters_bench {

		prediction_bench match;
		craters_player late;
		bool joined = false;
		craters_heard heard;

		craters_bench ( ) = default;

		~craters_bench ( );

		bool open ( check& report );

		world::entity wall ( stock::vector3d at, lathe::vector3 size, float cell );

		void step ( int32_t ticks );

	};

	void craters_hear ( world::system_context& context );

	void craters_listen ( world::schedule& plan, craters_heard& into );

	uint64_t craters_cells ( const world::world& in, world::entity one );

	bool craters_agree ( const net::publisher& from, const world::world& server, const net::mirror& to, const world::world& client, int32_t& volumes );

	void craters_are_cut_for_every_player ( check& report );

	void craters_reach_a_player_who_joins_late ( check& report );

	void craters_are_watched_as_late_as_the_rest ( check& report );

	void craters_are_sent_a_little_at_a_time ( check& report );

	void craters_come_along_to_the_next_scene ( check& report );

	void craters_refuse_broken_messages ( check& report );

	void cratering_tests ( suite& into );

}