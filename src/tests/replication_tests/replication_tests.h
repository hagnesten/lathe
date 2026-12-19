#pragma once

#include "tests/suite/suite.h"
#include "tests/transport_tests/transport_tests.h"
#include "net/replication/publisher/publisher.h"
#include "net/replication/mirror/mirror.h"
#include "net/replication/remote/remote.h"

#define REPLICATION_STEP 20000000ll

namespace tests {

	struct replication_bench {

		transport_pair link;
		world::world server;
		world::world client;
		net::publisher publisher;
		net::mirror mirror;
		int64_t tick = 0;
		int32_t budget = LINKS_SINGLE_MOST;
		int64_t snapshot_bytes = 0;
		stock::list < stock::list < double > > history;

	};

	bool replication_open ( replication_bench& bench, const net::sim_settings* rough );

	void replication_tick ( replication_bench& bench );

	world::entity replication_make ( world::world& in, double x, double y, double z, int32_t owner );

	void replication_place ( world::world& in, world::entity which, double x, double y, double z, double turn );

	world::entity replication_mirror_of ( replication_bench& bench, world::entity which );

	int32_t replication_count ( world::world& in );

	int32_t replication_mismatches ( replication_bench& bench, double slack );

	void replication_moving ( replication_bench& bench, const stock::list < world::entity >& moving, int64_t tick );

	void replication_remember ( replication_bench& bench, const stock::list < world::entity >& moving );

	int32_t replication_behind ( replication_bench& bench, const stock::list < world::entity >& moving );

	void catalog_lists_replicated_types_in_name_order ( check& report );

	void states_round_trip_quantized_values_and_rotations ( check& report );

	void generator_reads_replication_attributes ( check& report );

	void replication_converges_under_loss ( check& report );

	void replication_still_scene_sends_almost_nothing ( check& report );

	void replication_recovers_after_dropping_many_snapshots ( check& report );

	void replication_relevance_cuts_far_entities ( check& report );

	void replication_spawns_carry_every_component ( check& report );

	void replication_priority_keeps_to_the_budget ( check& report );

	void remote_events_cross_both_ways ( check& report );

	void replication_tests ( suite& into );

}