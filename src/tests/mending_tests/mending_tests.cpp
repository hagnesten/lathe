#include "tests/mending_tests/mending_tests.h"
#include "tests/bodies_tests/bodies_tests.h"
#include "tests/draping_tests/draping_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/pouring_tests/pouring_tests.h"
#include "tests/surfaces_tests/surfaces_tests.h"
#include "tests/zones_tests/zones_tests.h"
#include "net/replication/messages/messages.h"
#include "os/process/console/console.h"
#include "play/bodies/bodies.h"
#include "play/forming/forming.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "workshop/actions/actions.h"
#include "world/cells/cells.h"
#include "world/scenes/scenes.h"

tests::mending_bench::~mending_bench ( ) {

	play::forming_close ( );

}

void tests::mending_say ( const char* what ) {

	os::console_write ( what, stock::length ( what ) );

}

void tests::mending_scenery ( world::world& game ) {

	lathe::force_zone_3d wind;

	surfaces_slab ( game, 0.0, -0.5, 0.0, 40.0f, 1.0f, 40.0f );
	pouring_tank ( game, 8.0, 0.5f );
	wind.push = { 0.0f, 0.0f, 0.0f };
	wind.flow = { 4.0f, 0.0f, 1.0f };
	wind.gust = 0.5f;
	zones_make ( game, wind, 0.0, 2.5, 0.0, 6.0f, 4.0f, 6.0f );

}

bool tests::mending_player::open ( prediction_bench& match, uint64_t seed, bool watching ) {

	net::client_settings joining;
	stock::text why;

	world::world_start ( in );
	prediction_types ( in );
	play::bodies_add ( plan );
	mending_scenery ( in );
	joining.link.seed = seed;
	joining.join.watching = watching;

	return net::client_side_open ( player, in, plan, joining, net::endpoint_address ( match.authority.link ), &match.hub, match.now, why );

}

bool tests::mending_bench::open ( check& report ) {

	net::sim_settings rough;

	rough.delay = 40000000ll;
	rough.jitter = 5000000ll;
	rough.loss = 0.05f;
	rough.seed = 23;
	play::bodies_add ( match.server_plan );
	play::bodies_add ( match.client_plan );
	seen.resize ( MENDING_TESTS_KEPT );

	if ( !report.expect ( prediction_open ( match, &rough, 0.1 ), "a player connects through 40 ms each way with 5% loss" ) )
		return false;

	mending_scenery ( match.server );
	mending_scenery ( match.client );

	return true;

}

void tests::mending_bench::share ( world::entity one, bool mends ) {

	world::cells_put ( match.server, one, match.server.types.net_entity, lathe::net_entity ( ) );

	if ( mends )
		world::cells_put ( match.server, one, match.server.types.net_soft, lathe::net_soft ( ) );

}

bool tests::mending_lift ( const world::world& in, world::entity one, mending_seen& out ) {

	net::fold_lists all;
	net::fold_spot at;
	net::fold_shape shape;

	net::folds_read ( in, all );

	if ( !one.valid ( ) || !world::entities_alive ( in.entities, one ) || !net::folds_find ( in, all, one, at ) )
		return false;

	net::folds_shape ( all, at, shape );
	out.points = shape.points;
	out.serials = shape.serials;

	return true;

}

tests::mending_apart tests::mending_measure ( const mending_seen& a, const mending_seen& b ) {

	mending_apart made;
	int32_t j = 0;
	int32_t met = 0;

	for ( int32_t i = 0; i < a.points.count ( ); i++ ) {

		while ( !a.serials.empty ( ) && j < b.serials.count ( ) && b.serials [ j ] < a.serials [ i ] )
			j++;

		int32_t at = a.serials.empty ( ) ? i : j;

		if ( at >= b.points.count ( ) || ( !a.serials.empty ( ) && b.serials [ at ] != a.serials [ i ] ) )
			continue;

		double apart = static_cast < double > ( stock::length ( a.points [ i ] - b.points [ at ] ) );

		made.middle += apart;
		made.most = stock::max ( made.most, apart );
		met++;

	}

	made.middle /= stock::max ( met, 1 );
	made.uneven = a.points.count ( ) == b.points.count ( ) ? 0 : 1;
	made.missing = a.points.count ( ) - met;

	return made;

}

void tests::mending_bench::step ( int32_t ticks ) {

	for ( int32_t i = 0; i < ticks; i++ ) {

		prediction_step ( match, lathe::input ( ) );

		if ( joined )
			net::client_side_update ( late.player, match.now, nullptr );

		if ( !watched.valid ( ) )
			continue;

		mending_seen& kept = seen [ static_cast < int32_t > ( match.player.tick % MENDING_TESTS_KEPT ) ];

		kept.tick = mending_lift ( match.client, net::ids_local ( match.player.replicas.ids, net::ids_net ( match.authority.replicas.ids, watched ) ), kept ) ? match.player.tick : -1;

	}

}

tests::mending_apart tests::mending_bench::compare ( int32_t ticks ) {

	mending_apart made;

	for ( int32_t i = 0; i < ticks; i++ ) {

		mending_seen truth;

		step ( 1 );

		const mending_seen& kept = seen [ static_cast < int32_t > ( match.authority.tick % MENDING_TESTS_KEPT ) ];

		if ( kept.tick != match.authority.tick || !mending_lift ( match.server, watched, truth ) )
			continue;

		mending_apart one = mending_measure ( truth, kept );

		made.middle += one.middle;
		made.most = stock::max ( made.most, one.most );
		made.uneven += one.uneven;
		made.missing = stock::max ( made.missing, one.missing );
		made.ticks++;

	}

	made.middle /= stock::max ( made.ticks, 1 );

	return made;

}

void tests::mending_cloth_flies_alike_for_all ( check& report ) {

	double middles [ 2 ] = { };

	for ( int32_t pass = 0; pass < 2; pass++ ) {

		mending_bench bench;
		lathe::cloth_3d how;

		if ( !bench.open ( report ) )
			return;

		how.columns = 16;
		how.rows = 12;
		how.hold = lathe::CLOTH_SIDE;
		bench.watched = draping_add ( bench.match.server, { 0.0, 3.0, 0.0 }, how );
		bench.share ( bench.watched, pass == 1 );
		bench.step ( 192 );

		mending_apart apart = bench.compare ( 256 );

		report.expect ( apart.ticks > 200, "the player has the cloth" );
		report.expect ( apart.uneven == 0, "with as many points" );
		mending_say ( stock::writer ( ).add ( pass ? "  a flag put right: " : "  a flag left alone: " ).fixed ( apart.middle * 1000.0, 1 ).add ( " mm apart on average, " ).fixed ( apart.most * 1000.0, 1 ).add ( " mm at most, " ).number ( bench.match.player.mends.taken ).add ( " shapes\n" ).get ( ) );
		middles [ pass ] = apart.middle;

	}

	report.expect ( middles [ 1 ] < 0.01, "a flag put right by the server flies within 1 cm of the server's on average" );
	report.expect ( middles [ 1 ] < middles [ 0 ] * 0.1, "which is less than a tenth of what it is without" );

}

void tests::mending_only_the_server_tears ( check& report ) {

	mending_bench bench;
	lathe::cloth_3d how;

	if ( !bench.open ( report ) )
		return;

	how.columns = 12;
	how.rows = 12;
	how.strength = 1500.0f;
	bench.watched = draping_add ( bench.match.server, { -12.0, 3.0, 0.0 }, how );
	bench.share ( bench.watched, true );
	bench.step ( 96 );

	world::entity mine = net::ids_local ( bench.match.player.replicas.ids, net::ids_net ( bench.match.authority.replicas.ids, bench.watched ) );

	auto splits = [ & ] ( const world::world& in, world::entity one ) {

		net::fold_lists all;
		net::fold_spot at;

		net::folds_read ( in, all );

		return net::folds_find ( in, all, one, at ) ? all.cloths [ at.index ].rips.splits.count ( ) : -1;

	};

	report.same ( splits ( bench.match.server, bench.watched ), 0, "the curtain is whole" );

	world::entity pin = draping_pin ( bench.match.client, { -11.7, 2.0, 0.0 }, mine, 0.2f );

	for ( int32_t i = 0; i < 32; i++ ) {

		draping_move ( bench.match.client, pin, { -11.7, 2.0, i * 0.1 } );
		bench.step ( 1 );

	}

	report.same ( splits ( bench.match.client, mine ), 0, "a pull on the player's computer alone does not tear it" );
	world::world_destroy ( bench.match.client, pin );

	world::entity pull = draping_pin ( bench.match.server, { -11.7, 2.0, 0.0 }, bench.watched, 0.2f );

	for ( int32_t i = 0; i < 64; i++ ) {

		draping_move ( bench.match.server, pull, { -11.7, 2.0, i * 0.08 } );
		bench.step ( 1 );

	}

	world::world_destroy ( bench.match.server, pull );
	bench.step ( 64 );

	int32_t torn = splits ( bench.match.server, bench.watched );

	report.expect ( torn > 0, "a pull on the server tears it" );
	report.same ( splits ( bench.match.client, mine ), torn, "and the player has the same tear" );

}

void tests::mending_is_silent_at_rest ( check& report ) {

	mending_bench bench;
	lathe::cloth_3d how;

	if ( !bench.open ( report ) )
		return;

	how.columns = 10;
	how.rows = 10;
	how.hold = lathe::CLOTH_LOOSE;
	bench.watched = draping_add ( bench.match.server, { -9.0, 1.0, 9.0 }, how );
	bench.share ( bench.watched, true );
	bench.step ( 1024 );

	int64_t sent = bench.match.authority.folds.sent;
	mending_apart apart = bench.compare ( 128 );

	report.same ( bench.match.authority.folds.sent - sent, 0, "a cloth lying still costs nothing" );
	report.expect ( apart.most < 0.01, stock::writer ( ).add ( "and lies within 1 cm of the server's at every point, " ).fixed ( apart.most * 1000.0, 1 ).add ( " mm" ).get ( ) );

}

void tests::mending_pours_alike_for_all ( check& report ) {

	mending_bench bench;
	lathe::drops_3d how;

	if ( !bench.open ( report ) )
		return;

	world::world& game = bench.match.server;

	how.size = { 0.5f, 0.6f, 0.9f };
	bench.watched = pouring_add ( game, { 7.75, 0.3, 0.0 }, how );
	bench.share ( bench.watched, true );

	world::entity spout = pouring_spout ( game, { 8.2, 1.5, 0.0 }, bench.watched, 40.0f );
	world::entity drain = pouring_spout ( game, { 7.7, 0.1, 0.3 }, bench.watched, -25.0f );

	bench.share ( spout, false );
	bench.share ( drain, false );
	bench.step ( 128 );

	mending_apart apart = bench.compare ( 256 );

	report.expect ( apart.ticks > 200, "the player has the water" );
	mending_say ( stock::writer ( ).add ( "  water: " ).fixed ( apart.middle * 1000.0, 1 ).add ( " mm apart on average, " ).number ( apart.missing ).add ( " drops of " ).number ( pouring_count ( game, bench.watched ) ).add ( " not the same at most, " ).number ( apart.uneven ).add ( " ticks with another count, " ).number ( bench.match.player.mends.taken ).add ( " shapes\n" ).get ( ) );
	report.expect ( apart.middle < 0.02, "each drop is within 2 cm of the server's on average" );
	report.expect ( apart.missing * 10 < pouring_count ( game, bench.watched ), "and nine in ten are the same drops, with a drain that takes them" );
	world::world_destroy ( game, spout );
	world::world_destroy ( game, drain );
	bench.step ( 128 );
	apart = bench.compare ( 32 );
	report.same ( apart.uneven, 0, "with the taps shut both have as much" );
	report.same ( apart.missing, 0, "of the same drops" );

}

void tests::mending_reaches_who_comes_late ( check& report ) {

	mending_bench bench;
	lathe::cloth_3d how;
	lathe::drops_3d wet;

	bench.match.watchers = 1;
	bench.match.watch_delay = 1.0;

	if ( !bench.open ( report ) )
		return;

	how.columns = 12;
	how.rows = 12;
	how.strength = 1500.0f;
	wet.size = { 0.5f, 0.6f, 0.9f };

	world::entity cloth = draping_add ( bench.match.server, { 0.0, 3.0, 0.0 }, how );
	world::entity water = pouring_add ( bench.match.server, { 7.75, 0.3, 0.0 }, wet );
	world::entity pull = draping_pin ( bench.match.server, { 0.3, 2.0, 0.0 }, cloth, 0.2f );

	bench.share ( cloth, true );
	bench.share ( water, true );

	for ( int32_t i = 0; i < 64; i++ ) {

		draping_move ( bench.match.server, pull, { 0.3, 2.0, i * 0.08 } );
		bench.step ( 1 );

	}

	world::world_destroy ( bench.match.server, pull );
	bench.step ( 192 );
	report.expect ( bench.late.open ( bench.match, 41, true ), "a watcher joins, one second behind the game" );
	bench.joined = true;
	bench.step ( 256 );

	const net::id_map& ids = bench.late.player.replicas.ids;
	net::fold_lists all;
	net::fold_lists truth;
	net::fold_spot at;
	net::fold_spot from;

	net::folds_read ( bench.late.in, all );
	net::folds_read ( bench.match.server, truth );

	bool found = net::folds_find ( bench.late.in, all, net::ids_local ( ids, net::ids_net ( bench.match.authority.replicas.ids, cloth ) ), at ) && net::folds_find ( bench.match.server, truth, cloth, from );

	if ( !report.expect ( found, "the watcher has the curtain" ) )
		return;

	report.expect ( truth.cloths [ from.index ].rips.splits.count ( ) > 0, "which was torn before" );
	report.same ( all.cloths [ at.index ].rips.splits.count ( ), truth.cloths [ from.index ].rips.splits.count ( ), "and sees every tear" );

	mending_seen mine;
	mending_seen real;

	mending_lift ( bench.late.in, net::ids_local ( ids, net::ids_net ( bench.match.authority.replicas.ids, water ) ), mine );
	mending_lift ( bench.match.server, water, real );

	mending_apart apart = mending_measure ( real, mine );

	report.expect ( mine.points.count ( ) > 0 && apart.uneven == 0 && apart.missing == 0, "and the same drops of the water" );
	report.expect ( apart.middle < 0.02, stock::writer ( ).add ( "which has come to rest as on the server, " ).fixed ( apart.middle * 1000.0, 1 ).add ( " mm apart" ).get ( ) );

}

void tests::mending_costs_no_more_than_allowed ( check& report ) {

	mending_bench bench;
	lathe::cloth_3d how;
	lathe::net_soft rule;

	if ( !bench.open ( report ) )
		return;

	how.columns = 32;
	how.rows = 32;
	how.hold = lathe::CLOTH_SIDE;
	bench.watched = draping_add ( bench.match.server, { 0.0, 3.0, 0.0 }, how );
	bench.share ( bench.watched, true );
	rule.every = 0.0f;
	rule.most = 20.0f;
	world::cells_put ( bench.match.server, bench.watched, bench.match.server.types.net_soft, rule );
	bench.step ( 128 );

	int64_t before = bench.match.authority.folds.bytes;
	int64_t shapes = bench.match.authority.folds.sent;

	bench.step ( PREDICTION_RATE * 5 );
	before = bench.match.authority.folds.bytes - before;
	shapes = bench.match.authority.folds.sent - shapes;
	report.expect ( shapes > 5, "a waving flag of 1024 points is sent again and again" );
	report.expect ( before <= 5 * 20000 + 12000, stock::writer ( ).add ( "within the 20 KB a second it may cost, " ).fixed ( static_cast < double > ( before ) / 5000.0, 1 ).add ( " KB a second in shapes of " ).number ( before / stock::max < int64_t > ( shapes, 1 ) ).add ( " bytes" ).get ( ) );

}

void tests::mending_refuses_broken_messages ( check& report ) {

	mending_bench bench;
	lathe::cloth_3d how;
	lathe::drops_3d wet;

	if ( !bench.open ( report ) )
		return;

	how.columns = 6;
	how.rows = 6;
	wet.size = { 0.4f, 0.4f, 0.4f };
	wet.keep = 100.0f;

	world::entity cloth = draping_add ( bench.match.server, { 0.0, 3.0, 0.0 }, how );
	world::entity water = pouring_add ( bench.match.server, { 7.75, 0.3, 0.0 }, wet );

	bench.share ( cloth, true );
	bench.share ( water, true );
	bench.step ( 96 );

	const world::entity both [ 2 ] = { cloth, water };
	int32_t refused = 0;
	int32_t tried = 0;

	for ( world::entity one : both ) {

		uint32_t net = net::ids_net ( bench.match.authority.replicas.ids, one );
		net::fold_book book;
		net::fold_row& row = book.rows.emplace ( );
		stock::pack_writer message;

		row.net = net;
		row.local = one;
		report.expect ( net::folds_make ( book, row, bench.match.server, 1 ), "the server has a shape to send" );
		message.u8 ( MESSAGES_FOLDS );
		message.varint ( net );
		message.varint ( static_cast < uint64_t > ( bench.match.authority.tick ) );
		message.u8 ( static_cast < uint8_t > ( row.flags | FOLDS_TORN ) );
		message.raw ( row.torn.bytes.data ( ), row.torn.bytes.count ( ) );
		message.raw ( row.body.bytes.data ( ), row.body.bytes.count ( ) );
		message.finish ( );

		for ( int32_t size = 1; size < message.bytes.count ( ); size += 7 ) {

			refused += net::mending_take ( bench.match.player, message.bytes.data ( ), size ) ? 0 : 1;
			tried++;

		}

		for ( int32_t i = 1; i < message.bytes.count ( ); i++ ) {

			stock::list < uint8_t > bent = message.bytes;

			bent [ i ] = static_cast < uint8_t > ( bent [ i ] ^ ( 0x80u >> i % 8 ) );
			net::mending_take ( bench.match.player, bent.data ( ), bent.count ( ) );

		}

		report.expect ( net::mending_take ( bench.match.player, message.bytes.data ( ), message.bytes.count ( ) ), "a whole message is taken after all of that" );

	}

	report.same ( refused, tried, "every message that was cut short is refused" );
	bench.step ( 64 );
	report.expect ( net::client_side_ready ( bench.match.player ), "and the game goes on" );

}

void tests::mending_is_drawn_without_jumps ( check& report ) {

	mending_bench bench;
	lathe::cloth_3d how;
	stock::list < play::drape > all;
	stock::list < stock::vector3 > shown;
	stock::list < stock::vector3d > lines;
	double longest = 0.0;
	float jump = 0.0f;
	float most = 0.0f;
	int64_t taken = 0;

	if ( !bench.open ( report ) )
		return;

	how.columns = 12;
	how.rows = 12;
	bench.share ( draping_add ( bench.match.server, { -12.0, 3.0, 0.0 }, how ), true );
	bench.step ( 96 );
	play::draping_read ( bench.match.client, all );

	if ( !report.same ( all.count ( ), 1, "the player has the curtain" ) )
		return;

	for ( int32_t i = 0; i < all [ 0 ].state.points.count ( ); i++ )
		all [ 0 ].state.points [ i ] = all [ 0 ].state.points [ i ] + stock::vector3 { 0.0f, 0.0f, 0.2f };

	play::draping_save ( bench.match.client, all );

	for ( int32_t i = 0; i < 48; i++ ) {

		uint64_t before = draping_hash ( bench.match.client );

		net::client_side_view_begin ( bench.match.player, 1.0 );
		play::draping_read ( bench.match.client, all );
		shown = all [ 0 ].state.points;
		net::client_side_view_end ( bench.match.player );
		report.expect ( draping_hash ( bench.match.client ) == before, "drawing leaves the game as it was" );
		bench.step ( 1 );
		net::client_side_view_begin ( bench.match.player, 0.0 );
		play::draping_read ( bench.match.client, all );

		for ( int32_t k = 0; k < shown.count ( ); k++ )
			jump = stock::max ( jump, stock::length ( all [ 0 ].state.before [ k ] - shown [ k ] ) );

		net::client_side_view_end ( bench.match.player );

		if ( bench.match.player.mends.taken != taken )
			most = stock::max ( most, bench.match.player.mends.rows [ 0 ].apart );

		if ( net::mending_lines ( bench.match.player, lines ) )
			for ( int32_t k = 0; k < lines.count ( ); k += 2 )
				longest = stock::max ( longest, stock::length ( lines [ k + 1 ] - lines [ k ] ) );

		taken = bench.match.player.mends.taken;

	}

	report.expect ( most > 0.05f, "a curtain that was off is put right" );
	report.expect ( longest > 0.05 && longest < static_cast < double > ( most ) * 1.001, "the scene view shows as lines what the picture still has to close" );
	report.expect ( jump < 0.002f, stock::writer ( ).add ( "and what is drawn never jumps, " ).fixed ( static_cast < double > ( jump ) * 1000.0, 2 ).add ( " mm at most from one tick to the next" ).get ( ) );

}

void tests::mending_is_added_by_an_action ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	lathe::net_soft rule;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	stock::text cube = workshop::actions_command ( registry, at, "entity_create_3d kind=cube" ).value;
	stock::text sheet = workshop::actions_command ( registry, at, "cloth_add" ).value;
	stock::text water = workshop::actions_command ( registry, at, "liquid_add" ).value;
	world::entity one = world::scenes_find ( bench.game, workshop::actions_id ( sheet.get ( ) ) );
	int32_t steps = bench.doc.at;

	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "alike_add id=" ).add ( cube ).get ( ) ).fine, "a cube has no shape to send" );
	report.expect ( workshop::actions_command ( registry, at, stock::writer ( ).add ( "alike_add most=20 id=" ).add ( sheet ).get ( ) ).fine && bench.doc.at == steps + 1, "a cloth has, in one step" );
	report.expect ( world::cells_read ( bench.game, one, bench.game.types.net_soft, rule ) && rule.most == 20.0f && rule.every == 0.2f && world::world_has ( bench.game, one, bench.game.types.net_entity ), "and the server sends it" );

	stock::text tap = workshop::actions_command ( registry, at, stock::writer ( ).add ( "liquid_add kind=spout id=" ).add ( water ).get ( ) ).value;
	world::entity pouring = world::scenes_find ( bench.game, workshop::actions_id ( tap.get ( ) ) );

	report.expect ( pouring.valid ( ) && !world::world_has ( bench.game, pouring, bench.game.types.net_entity ), "a tap pours into the liquid" );
	report.expect ( workshop::actions_command ( registry, at, stock::writer ( ).add ( "alike_add id=" ).add ( water ).get ( ) ).fine, "a liquid has a shape too" );
	report.expect ( world::world_has ( bench.game, pouring, bench.game.types.net_entity ), "and its tap is sent with it" );
	play::forming_close ( );

}

void tests::mending_tests ( suite& into ) {

	into.add ( "mending_is_added_by_an_action", mending_is_added_by_an_action );
	into.add ( "mending_is_drawn_without_jumps", mending_is_drawn_without_jumps );
	into.add ( "mending_cloth_flies_alike_for_all", mending_cloth_flies_alike_for_all );
	into.add ( "mending_only_the_server_tears", mending_only_the_server_tears );
	into.add ( "mending_is_silent_at_rest", mending_is_silent_at_rest );
	into.add ( "mending_pours_alike_for_all", mending_pours_alike_for_all );
	into.add ( "mending_reaches_who_comes_late", mending_reaches_who_comes_late );
	into.add ( "mending_costs_no_more_than_allowed", mending_costs_no_more_than_allowed );
	into.add ( "mending_refuses_broken_messages", mending_refuses_broken_messages );

}