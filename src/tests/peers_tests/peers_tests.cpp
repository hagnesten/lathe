#include "tests/peers_tests/peers_tests.h"
#include "tests/prediction_tests/prediction_tests.h"
#include "net/replication/messages/messages.h"
#include "net/sessions/ticking/ticking.h"
#include "world/events/events.h"
#include "world/resources/resources.h"
#include "world/snapshots/snapshots.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

tests::peers_bench::~peers_bench ( ) {

	for ( peers_guest* guest : guests )
		stock::destroy ( guest );

}

void tests::peers_prepare ( peers_side& side, int32_t rate ) {

	stock::text why;
	int32_t id = TYPES_NONE;
	world::type_record facts;
	world::type_record order;
	double step = 1.0 / rate;
	const char* names [ 5 ] = { "peers_seats", "test_move", "peers_throw", "peers_fall", "peers_count" };
	const world::system_run runs [ 5 ] = { peers_seats, prediction_move, peers_throw, peers_fall, peers_count };
	const char* counted [ 7 ] = { "joined", "left", "thrown", "landed", "moved", "ordered", "asked" };

	world::world_start ( side.in );
	prediction_types ( side.in );
	facts.name = stock::text ( "test::facts" );
	facts.role = world::type_role::RESOURCE;
	facts.size = sizeof ( peers_facts );
	facts.align = 4;

	for ( int32_t i = 0; i < 7; i++ )
		facts.fields.push ( world::field_make ( counted [ i ], world::field_kind::INT32, i * 4 ) );

	world::types_add ( side.in.types, facts, id, why );
	order.name = stock::text ( "test::order" );
	order.role = world::type_role::EVENT;
	order.size = 8;
	order.align = 4;
	order.flow = TYPES_FLOW_TO_SERVER;
	order.fields.push ( world::field_make ( "sender", world::field_kind::INT32, 0 ) );
	order.fields.push ( world::field_make ( "amount", world::field_kind::INT32, 4 ) );
	world::types_add ( side.in.types, order, id, why );
	stock::bytes_copy ( world::resource_add ( side.in, side.in.types.tick ), &step, 8 );
	world::resource_add ( side.in, world::types_find ( side.in.types, "test::facts" ) );
	world::query_add ( side.moved, side.in.types.position, world::query_access::CHANGED );
	world::query_keep ( side.in, side.moved, 1 );

	for ( int32_t i = 0; i < 5; i++ ) {

		world::system_record made;

		made.name = stock::text ( names [ i ] );
		made.run = runs [ i ];
		made.given = &side;
		made.module = -1;
		world::schedule_add ( side.plan, made );

	}

	const world::phase phases [ 4 ] = { world::phase::INPUT, world::phase::BEFORE_TICK, world::phase::TICK, world::phase::AFTER_TICK };

	for ( world::phase when : phases ) {

		world::system_record made;

		made.name = stock::writer ( ).add ( "peers_ask_" ).add ( world::phase_name ( when ) ).get ( );
		made.when = when;
		made.run = peers_ask;
		made.given = &side;
		made.module = -1;
		world::schedule_add ( side.plan, made );

	}

}

void tests::peers_seats ( world::system_context& context ) {

	world::world& in = *context.in;
	peers_facts* facts = reinterpret_cast < peers_facts* > ( world::resource_add ( in, world::types_find ( in.types, "test::facts" ) ) );
	int32_t runner = world::types_find ( in.types, "test::runner" );
	int32_t count = 0;
	const lathe::net_peer* told = reinterpret_cast < const lathe::net_peer* > ( world::events_read ( in, in.types.net_peer, count ) );
	stock::list < lathe::net_peer > news;

	news.add ( told, count );

	for ( const lathe::net_peer& one : news ) {

		facts->joined += one.joined ? 1 : 0;
		facts->left += one.joined ? 0 : 1;

		if ( one.joined ) {

			const int32_t types [ 4 ] = { in.types.position, in.types.net_entity, in.types.net_input, runner };
			world::entity made = world::world_create_with ( in, types, 4 );

			stock::bytes_copy ( world::world_write ( in, made, in.types.net_entity ) + 4, &one.slot, 4 );

			continue;

		}

		world::query all;
		world::query_walk walk;
		world::query_chunk chunk;
		stock::list < world::entity > gone;

		world::query_add ( all, in.types.net_entity, world::query_access::READ );

		while ( world::query_next ( in, all, walk, chunk ) )
			for ( int32_t r = 0; r < chunk.count; r++ )
				if ( stock::bytes_equal ( chunk.arrays [ 0 ] + static_cast < int64_t > ( r ) * TYPES_NET_ENTITY_SIZE + 4, &one.slot, 4 ) )
					gone.push ( chunk.ids [ r ] );

		for ( world::entity which : gone )
			world::world_destroy ( in, which );

	}

	const int32_t* orders = reinterpret_cast < const int32_t* > ( world::events_read ( in, world::types_find ( in.types, "test::order" ), count ) );

	for ( int32_t i = 0; i < count; i++ ) {

		facts->ordered = facts->ordered * 31 + ( orders [ i * 2 ] + 1 ) * orders [ i * 2 + 1 ];
		facts->asked += orders [ i * 2 + 1 ] == PEERS_ASKED ? 1 : 0;

	}

}

void tests::peers_ask ( world::system_context& context ) {

	world::world& in = *context.in;
	const peers_side& side = *static_cast < const peers_side* > ( context.record->given );
	const int32_t order [ 2 ] = { -1, PEERS_ASKED };
	int64_t tick = 0;

	stock::bytes_copy ( &tick, world::resource_read ( in, in.types.tick ) + 8, 8 );

	if ( tick >= side.asks_from && tick < side.asks_until && tick % 5 == 0 )
		world::events_post ( in, world::types_find ( in.types, "test::order" ), order, 8 );

}

void tests::peers_throw ( world::system_context& context ) {

	world::world& in = *context.in;
	peers_facts* facts = reinterpret_cast < peers_facts* > ( world::resource_add ( in, world::types_find ( in.types, "test::facts" ) ) );
	int32_t target = world::types_find ( in.types, "test::target" );
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	stock::list < double > from;

	world::query_add ( all, in.types.net_input, world::query_access::READ );
	world::query_add ( all, in.types.position, world::query_access::READ );

	while ( world::query_next ( in, all, walk, chunk ) )
		for ( int32_t r = 0; r < chunk.count; r++ )
			if ( ( reinterpret_cast < const lathe::net_input* > ( chunk.arrays [ 0 ] ) [ r ].pressed & 1u ) != 0 )
				from.add ( reinterpret_cast < const double* > ( chunk.arrays [ 1 ] ) + static_cast < int64_t > ( r ) * 3, 3 );

	for ( int32_t i = 0; i < from.count ( ) && facts->thrown - facts->landed < PEERS_THROWN_MOST; i += 3 ) {

		const int32_t types [ 2 ] = { in.types.position, target };
		world::entity made = world::world_create_with ( in, types, 2 );
		const double place [ 3 ] = { from [ i ], from [ i + 1 ] + 2.0, from [ i + 2 ] };

		stock::bytes_copy ( world::world_write ( in, made, in.types.position ), place, 24 );
		facts->thrown++;

	}

}

void tests::peers_fall ( world::system_context& context ) {

	world::world& in = *context.in;
	peers_facts* facts = reinterpret_cast < peers_facts* > ( world::resource_add ( in, world::types_find ( in.types, "test::facts" ) ) );
	float step = static_cast < float > ( net::ticking_step ( in ) );
	world::query all;
	world::query_walk walk;
	world::query_chunk chunk;
	stock::list < world::entity > landed;

	world::query_add ( all, world::types_find ( in.types, "test::target" ), world::query_access::WRITE );
	world::query_add ( all, in.types.position, world::query_access::WRITE );

	while ( world::query_next ( in, all, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			float* speed = reinterpret_cast < float* > ( chunk.arrays [ 0 ] ) + static_cast < int64_t > ( r ) * 2;
			double* place = reinterpret_cast < double* > ( chunk.arrays [ 1 ] ) + static_cast < int64_t > ( r ) * 3;

			*speed -= 9.8f * step;
			place [ 1 ] += static_cast < double > ( *speed * step );

			if ( place [ 1 ] < 0.0 )
				landed.push ( chunk.ids [ r ] );

		}

	}

	for ( world::entity one : landed )
		world::world_destroy ( in, one );

	facts->landed += landed.count ( );

}

void tests::peers_count ( world::system_context& context ) {

	world::world& in = *context.in;
	world::query& moved = static_cast < peers_side* > ( context.record->given )->moved;
	world::query_walk walk;
	world::query_chunk chunk;
	int32_t rows = 0;

	while ( world::query_next ( in, moved, walk, chunk ) )
		rows += chunk.count;

	world::query_finish ( in, moved );
	reinterpret_cast < peers_facts* > ( world::resource_add ( in, world::types_find ( in.types, "test::facts" ) ) )->moved += rows;

}

tests::peers_facts tests::peers_read ( const world::world& in ) {

	peers_facts facts;

	stock::bytes_copy ( &facts, world::resource_read ( in, world::types_find ( in.types, "test::facts" ) ), sizeof ( facts ) );

	return facts;

}

bool tests::peers_bench::open ( check& report, int32_t delay, int32_t guesses ) {

	net::server_settings serving;
	stock::text why;

	step = 1000000000ll / rate;
	luck = stock::random_seeded ( 77 );
	serving.together = true;
	serving.players = FRAMES_PLAYERS_MOST;
	serving.input_delay = delay;
	serving.guesses = guesses;
	serving.link.seed = 501;
	peers_prepare ( server, rate );

	bool opened = net::server_side_open ( authority, server.in, server.plan, serving, nullptr, &hub, why );

	return report.expect ( opened, why.get ( ) );

}

tests::peers_guest* tests::peers_bench::join ( check& report, int64_t delay ) {

	peers_guest* made = stock::create < peers_guest > ( stock::memory_tag::NET );
	net::client_settings joining;
	stock::text why;

	guests.push ( made );
	peers_prepare ( made->side, rate );
	joining.link.seed = 600 + guests.count ( );
	joining.simulate = true;
	joining.conditions.delay = delay;
	joining.conditions.jitter = delay / 8;
	joining.conditions.loss = 0.03f;
	joining.conditions.seed = 900 + guests.count ( );

	bool opened = net::client_side_open ( made->session, made->side.in, made->side.plan, joining, net::endpoint_address ( authority.link ), &hub, now, why );

	if ( !report.expect ( opened, why.get ( ) ) )
		return nullptr;

	for ( int32_t i = 0; i < rate * 3 && !net::client_side_ready ( made->session ); i++ )
		play ( 1 );

	return report.expect ( net::client_side_ready ( made->session ), "the player is in the game" ) ? made : nullptr;

}

void tests::peers_bench::play ( int32_t ticks ) {

	for ( int32_t t = 0; t < ticks; t++ ) {

		net::server_side_tick ( authority, now );

		for ( peers_guest* guest : guests ) {

			lathe::input& given = guest->holding;

			if ( stock::random_chance ( luck, 0.1f ) ) {

				given.move = { stock::random_between ( luck, -1.0f, 1.0f ), stock::random_between ( luck, -1.0f, 1.0f ) };
				given.buttons ^= 1u;
				given.pressed = given.buttons & 1u;

			}

			net::client_side_update ( guest->session, now, &given );
			given.pressed = 0;
			net::client_side_view_begin ( guest->session, 1.0 );

			if ( guest->session.peers.loaded && ++guest->turns % rate == 0 ) {

				const int32_t order [ 2 ] = { -1, static_cast < int32_t > ( guest->turns / rate ) };

				world::events_post ( guest->side.in, world::types_find ( guest->side.in.types, "test::order" ), order, 8 );

			}

			net::client_side_view_end ( guest->session );

		}

		now += step;

	}

}

void tests::peers_bench::settle ( ) {

	for ( int32_t t = 0; t < rate * 2; t++ ) {

		for ( peers_guest* guest : guests )
			net::client_side_update ( guest->session, now, nullptr );

		now += step;

	}

}

bool tests::peers_agree ( const peers_bench& bench, stock::text& how ) {

	peers_facts truth = peers_read ( bench.server.in );
	stock::writer said;
	bool same = true;

	said.add ( "tick " ).number ( bench.authority.tick );

	for ( const peers_guest* guest : bench.guests ) {

		const net::peer_follow& peers = guest->session.peers;
		const net::peer_state& kept = peers.states [ static_cast < int32_t > ( bench.authority.tick % peers.states.count ( ) ) ];
		peers_side copy;

		peers_prepare ( copy, bench.rate );

		bool found = kept.tick == bench.authority.tick && peers.checked >= kept.tick && world::snapshot_restore ( copy.in, kept.kept );
		peers_facts seen = peers_read ( copy.in );

		same = same && found && net::frames_hash ( copy.in ) == net::frames_hash ( const_cast < world::world& > ( bench.server.in ) ) && stock::bytes_equal ( &seen, &truth, sizeof ( truth ) );
		said.add ( "; " ).number ( guest->session.corrections ).add ( " runs again, " ).number ( peers.waits ).add ( " waits, " ).number ( peers.reloads ).add ( " worlds again, at " ).number ( kept.tick ).add ( " of " ).number ( peers.known ).add ( " " ).add ( peers.differs );

	}

	how = said.take ( );

	return same;

}

void tests::every_computer_runs_the_same_game ( check& report ) {

	const int32_t rates [ 4 ] = { 32, 64, 128, 300 };

	for ( int32_t rate : rates ) {

		peers_bench bench;
		stock::text how;
		bool agreed = false;
		int64_t reruns = 0;

		bench.rate = rate;

		if ( !bench.open ( report, 2, 16 ) )
			return;

		for ( int32_t i = 0; i < PEERS_PLAYERS; i++ )
			if ( !bench.join ( report, 10000000ll * ( i + 1 ) ) )
				return;

		bench.play ( rate * 6 );
		bench.settle ( );

		peers_facts facts = peers_read ( bench.server.in );

		agreed = peers_agree ( bench, how );
		report.expect ( agreed, how.get ( ) );
		report.expect ( facts.joined == PEERS_PLAYERS && facts.thrown > 20 && facts.landed > 10 && facts.ordered != 0, "with players, throws, landings and orders in it" );
		report.same ( bench.authority.order.differing, 0, "and no computer's world ever differed from the server's" );

		for ( const peers_guest* guest : bench.guests ) {

			reruns += guest->session.corrections;
			report.same ( guest->session.peers.reloads, 0, "or had to be sent again" );

		}

		report.expect ( reruns > 10, "though wrong guesses ran ticks again" );

	}

}

void tests::events_asked_for_on_the_tick_reach_every_computer_once ( check& report ) {

	peers_bench bench;
	stock::text how;
	bool agreed = false;
	int64_t reruns = 0;

	if ( !bench.open ( report, 2, 16 ) )
		return;

	for ( int32_t i = 0; i < PEERS_PLAYERS; i++ )
		if ( !bench.join ( report, 10000000ll * ( i + 1 ) ) )
			return;

	int64_t from = bench.authority.tick + bench.rate;

	bench.server.asks_from = from;
	bench.server.asks_until = from + 300;

	for ( peers_guest* guest : bench.guests ) {

		guest->side.asks_from = from;
		guest->side.asks_until = from + 300;

	}

	bench.play ( bench.rate * 3 + 300 );
	bench.settle ( );

	for ( const peers_guest* guest : bench.guests )
		reruns += guest->session.corrections;

	report.expect ( reruns > 10, "wrong guesses run ticks again" );
	report.same ( peers_read ( bench.server.in ).asked, 720, "three players' systems ask in each phase of 60 ticks, and each event is heard once" );
	agreed = peers_agree ( bench, how );
	report.expect ( agreed, how.get ( ) );

}
void tests::without_guesses_nothing_is_run_twice ( check& report ) {

	peers_bench bench;
	stock::text how;
	bool agreed = false;

	if ( !bench.open ( report, 4, 0 ) )
		return;

	for ( int32_t i = 0; i < PEERS_PLAYERS; i++ )
		if ( !bench.join ( report, 20000000ll ) )
			return;

	bench.play ( bench.rate * 4 );

	for ( const peers_guest* guest : bench.guests )
		report.expect ( guest->session.peers.ran <= guest->session.peers.known && guest->session.corrections == 0, "a player only runs ticks whose input is all there" );

	bench.settle ( );
	agreed = peers_agree ( bench, how );
	report.expect ( agreed, how.get ( ) );

}

void tests::a_player_joins_and_leaves_a_game_run_together ( check& report ) {

	peers_bench bench;
	stock::text how;
	bool agreed = false;

	if ( !bench.open ( report, 2, 12 ) || !bench.join ( report, 20000000ll ) )
		return;

	bench.play ( bench.rate * 3 );

	if ( !bench.join ( report, 40000000ll ) )
		return;

	bench.play ( bench.rate * 3 );
	net::client_side_close ( bench.guests [ 0 ]->session, bench.now );
	stock::destroy ( bench.guests [ 0 ] );
	bench.guests.remove ( 0 );
	bench.play ( bench.rate * 3 );
	bench.settle ( );

	peers_facts facts = peers_read ( bench.server.in );

	report.expect ( facts.joined == 2 && facts.left == 1, "one player joined late and the first left" );
	agreed = peers_agree ( bench, how );
	report.expect ( agreed, how.get ( ) );
	report.same ( bench.authority.order.differing, 0, "and the late player's world was the server's from the start" );

}

void tests::a_computer_that_differs_is_told_what_and_put_right ( check& report ) {

	peers_bench bench;
	stock::text how;
	bool agreed = false;

	if ( !bench.open ( report, 2, 8 ) || !bench.join ( report, 20000000ll ) )
		return;

	bench.play ( bench.rate * 6 );

	peers_guest& guest = *bench.guests [ 0 ];

	for ( net::peer_state& kept : guest.session.peers.states )
		for ( world::world_resource& one : kept.kept.resources )
			if ( one.type == world::types_find ( guest.side.in.types, "test::facts" ) )
				one.bytes [ 20 ]++;

	reinterpret_cast < peers_facts* > ( world::resource_add ( guest.side.in, world::types_find ( guest.side.in.types, "test::facts" ) ) )->ordered++;
	bench.play ( bench.rate * 4 );
	bench.settle ( );
	report.expect ( bench.authority.order.differing == 1 && guest.session.peers.reloads == 1, stock::writer ( ).add ( "the server notices once: " ).number ( bench.authority.order.differing ).get ( ) );
	report.same ( guest.session.peers.differs, "test::facts", "the player is told what differed" );
	agreed = peers_agree ( bench, how );
	report.expect ( agreed, how.get ( ) );

}

void tests::change_queries_see_the_same_after_a_rewind ( check& report ) {

	peers_side side;

	peers_prepare ( side, 64 );

	const int32_t types [ 1 ] = { side.in.types.position };
	world::entity still = world::world_create_with ( side.in, types, 1 );
	world::snapshot mark;

	auto changed = [ & ] ( ) {

		world::query_walk walk;
		world::query_chunk chunk;
		int32_t rows = 0;

		while ( world::query_next ( side.in, side.moved, walk, chunk ) )
			rows += chunk.count;

		world::query_finish ( side.in, side.moved );
		side.in.tick++;

		return rows;

	};

	report.same ( changed ( ), 1, "a made entity is a change" );
	report.same ( changed ( ), 0, "seen once" );
	world::snapshot_take ( side.in, mark );
	world::world_write ( side.in, still, side.in.types.position );
	report.same ( changed ( ), 1, "a write is another" );
	report.same ( changed ( ), 0, "seen once too" );
	report.expect ( world::snapshot_restore ( side.in, mark ), "the world goes back to before the write" );
	report.same ( changed ( ), 0, "where the query had seen everything" );
	world::world_write ( side.in, still, side.in.types.position );
	report.same ( changed ( ), 1, "and a write there is seen again" );

}

void tests::damaged_frames_and_worlds_are_refused ( check& report ) {

	peers_bench bench;

	if ( !bench.open ( report, 2, 8 ) || !bench.join ( report, 20000000ll ) )
		return;

	bench.play ( bench.rate * 2 );

	const net::net_catalog& catalog = bench.authority.replicas.catalog;
	net::peer_world world_copy;
	net::peer_news news;
	stock::pack_writer sent [ 2 ];

	for ( int64_t tick = bench.authority.tick - 9; tick <= bench.authority.tick; tick++ )
		news.frames.push ( bench.authority.order.kept [ static_cast < int32_t > ( tick % FRAMES_KEPT ) ] );

	news.tick = bench.authority.tick;
	news.early [ 0 ].push ( bench.guests [ 0 ]->holding );
	net::frames_news_write ( news, news.frames.count ( ), sent [ 0 ] );
	world_copy.last = news.frames.back ( );
	net::worlds_copy ( bench.server.in, world_copy );
	report.expect ( net::worlds_write ( world_copy, sent [ 1 ] ), "the world is written" );

	net::peer_news read;
	net::peer_world read_world;
	stock::pack_reader whole [ 2 ] = { { sent [ 0 ].bytes.data ( ), sent [ 0 ].bytes.count ( ) }, { sent [ 1 ].bytes.data ( ), sent [ 1 ].bytes.count ( ) } };

	report.expect ( net::frames_news_read ( whole [ 0 ], catalog, read ) && read.frames.count ( ) == 10 && net::frames_same ( read.frames [ 9 ], news.frames [ 9 ] ) && read.early [ 0 ].count ( ) == 1, "ten frames read back as they were" );
	report.expect ( net::worlds_read ( whole [ 1 ], catalog, read_world ) && read_world.bytes.count ( ) == world_copy.bytes.count ( ), "and so does the world" );

	for ( int32_t kind = 0; kind < 2; kind++ ) {

		const stock::list < uint8_t >& good = sent [ kind ].bytes;

		for ( int32_t round = 0; round < 4000; round++ ) {

			stock::list < uint8_t > bad = good;
			bool cut = round % 2 == 0;

			if ( cut )
				bad.resize ( static_cast < int32_t > ( stock::random_below ( bench.luck, static_cast < uint32_t > ( good.count ( ) - 1 ) ) ) + 1 );
			else
				for ( int32_t i = 0; i < 3; i++ )
					bad [ static_cast < int32_t > ( stock::random_below ( bench.luck, static_cast < uint32_t > ( good.count ( ) ) ) ) ] ^= static_cast < uint8_t > ( 1u << stock::random_below ( bench.luck, 8 ) );

			stock::pack_reader in ( bad.data ( ), bad.count ( ) );

			if ( kind == 0 ) {

				net::peer_news taken;

				net::frames_news_read ( in, catalog, taken );
				report.expect ( taken.frames.count ( ) <= FRAMES_SENT_MOST, "a damaged message never holds more frames than one may" );

				continue;

			}

			peers_side into;
			net::peer_world taken;
			stock::text why;

			if ( !net::worlds_read ( in, catalog, taken ) )
				continue;

			peers_prepare ( into, 64 );

			if ( net::worlds_load ( taken, into.in, why ) )
				net::ticking_run ( into.in, into.plan, nullptr, 1, &catalog );

		}

	}

	bench.play ( bench.rate );
	bench.settle ( );

	stock::text how;
	bool agreed = false;

	agreed = peers_agree ( bench, how );
	report.expect ( agreed, how.get ( ) );

}

void tests::peers_tests ( suite& into ) {

	into.add ( "every_computer_runs_the_same_game", every_computer_runs_the_same_game );
	into.add ( "events_asked_for_on_the_tick_reach_every_computer_once", events_asked_for_on_the_tick_reach_every_computer_once );
	into.add ( "without_guesses_nothing_is_run_twice", without_guesses_nothing_is_run_twice );
	into.add ( "a_player_joins_and_leaves_a_game_run_together", a_player_joins_and_leaves_a_game_run_together );
	into.add ( "a_computer_that_differs_is_told_what_and_put_right", a_computer_that_differs_is_told_what_and_put_right );
	into.add ( "change_queries_see_the_same_after_a_rewind", change_queries_see_the_same_after_a_rewind );
	into.add ( "damaged_frames_and_worlds_are_refused", damaged_frames_and_worlds_are_refused );

}