#include "tests/following_tests/following_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "play/following/following.h"
#include "stock/math/positions/positions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "workshop/journal/journal.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"

void tests::following_bench_start ( following_bench& bench ) {

	world::world_start ( bench.game );
	play::following_add ( bench.plan );
	world::schedule_build ( bench.plan );

}

world::entity tests::following_make ( following_bench& bench, double x, double y, double z ) {

	world::entity made = world::world_create ( bench.game );

	world::cells_put ( bench.game, made, bench.game.types.position, stock::vector3d { x, y, z } );

	return made;

}

bool tests::following_at ( const following_bench& bench, world::entity one, double x, double y, double z ) {

	return stock::near ( world::transforms_world ( bench.game, one ).position, stock::vector3d { x, y, z }, FOLLOWING_NEAR );

}

void tests::following_keeps_its_place_beside_a_target ( check& report ) {

	following_bench bench;
	lathe::follow how;

	following_bench_start ( bench );

	world::world& in = bench.game;
	world::entity cart = following_make ( bench, 10.0, 0.0, 0.0 );
	world::entity shelf = following_make ( bench, 100.0, 0.0, 0.0 );
	world::entity box = following_make ( bench, -88.0, 0.0, 0.0 );

	world::hierarchy_set_parent ( in, box, shelf, 0 );
	how.targets [ 0 ] = world::cells_entity ( cart );
	how.turn = lathe::FOLLOW_COPY;
	how.size = true;
	play::following_hold ( in, box, how );
	world::cells_put ( in, box, in.types.follow, how );
	world::schedule_tick ( bench.plan, in, nullptr );
	report.expect ( following_at ( bench, box, 12.0, 0.0, 0.0 ), "nothing moves while the target stands still" );

	stock::quaternion quarter = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, LATHE_PI * 0.5f );

	world::cells_put ( in, cart, in.types.position, stock::vector3d { 20.0, 1.0, 0.0 } );
	world::cells_put ( in, cart, in.types.rotation, quarter );
	world::cells_put ( in, cart, in.types.scale, stock::vector3 { 2.0f, 2.0f, 2.0f } );
	world::schedule_tick ( bench.plan, in, nullptr );

	world::placed_transform stands = world::transforms_world ( in, box );

	report.expect ( following_at ( bench, box, 20.0, 1.0, -2.0 ), "a carried offset turns with the target, whatever the follower's own parent" );
	report.expect ( stock::abs ( stock::dot ( stands.rotation, quarter ) ) > 0.9999f && stock::abs ( stands.scale.x - 2.0f ) < 0.001f, "and it turns and grows as the target does" );

	how.carried = false;
	how.offsets [ 0 ] = { 2.0f, 0.0f, 0.0f };
	how.along_y = false;
	world::cells_put ( in, box, in.types.follow, how );
	world::cells_put ( in, cart, in.types.position, stock::vector3d { 30.0, 7.0, 0.0 } );
	world::schedule_tick ( bench.plan, in, nullptr );
	report.expect ( following_at ( bench, box, 32.0, 1.0, 0.0 ), "an offset that is not carried stays in the world's directions, and an axis can be left alone" );

	world::world_add ( in, cart, in.types.resting );
	world::cells_put ( in, cart, in.types.position, stock::vector3d { 0.0, 0.0, 0.0 } );
	world::schedule_tick ( bench.plan, in, nullptr );
	report.expect ( following_at ( bench, box, 32.0, 1.0, 0.0 ), "a target that is turned off is not followed" );
	world::world_destroy ( in, cart );
	world::schedule_tick ( bench.plan, in, nullptr );
	report.expect ( following_at ( bench, box, 32.0, 1.0, 0.0 ), "and one that is gone leaves it where it is" );

}

void tests::following_faces_a_target ( check& report ) {

	following_bench bench;
	lathe::follow how;

	following_bench_start ( bench );

	world::world& in = bench.game;
	world::entity moth = following_make ( bench, 3.0, 4.0, -5.0 );
	world::entity eye = following_make ( bench, 0.0, 4.0, 0.0 );
	stock::vector3 toward = stock::normalize ( stock::vector3 { 3.0f, 0.0f, -5.0f } );

	how.targets [ 0 ] = world::cells_entity ( moth );
	how.turn = lathe::FOLLOW_FACE;
	how.place = false;
	world::cells_put ( in, eye, in.types.follow, how );
	world::schedule_tick ( bench.plan, in, nullptr );

	stock::quaternion turned = world::transforms_world ( in, eye ).rotation;

	report.expect ( stock::dot ( stock::rotate ( turned, { 0.0f, 0.0f, -1.0f } ), toward ) > 0.9999f && stock::rotate ( turned, { 0.0f, 1.0f, 0.0f } ).y > 0.9999f, "its front points at the target with its top up" );
	report.expect ( following_at ( bench, eye, 0.0, 4.0, 0.0 ), "and it stays where it is" );

	how.front = { 1.0f, 0.0f, 0.0f };
	world::cells_put ( in, eye, in.types.follow, how );
	world::schedule_tick ( bench.plan, in, nullptr );
	report.expect ( stock::dot ( stock::rotate ( world::transforms_world ( in, eye ).rotation, { 1.0f, 0.0f, 0.0f } ), toward ) > 0.9999f, "another side can be its front" );

	world::cells_put ( in, moth, in.types.position, stock::vector3d { 0.0, 4.0, 0.0 } );
	turned = world::transforms_world ( in, eye ).rotation;
	world::schedule_tick ( bench.plan, in, nullptr );
	report.expect ( stock::abs ( stock::dot ( turned, world::transforms_world ( in, eye ).rotation ) ) > 0.9999f, "a target at the same place leaves its turn alone" );

}

void tests::following_goes_between_targets_and_rest ( check& report ) {

	following_bench bench;
	lathe::follow how;

	following_bench_start ( bench );

	world::world& in = bench.game;
	world::entity left = following_make ( bench, 0.0, 0.0, 0.0 );
	world::entity right = following_make ( bench, 8.0, 0.0, 0.0 );
	world::entity swing = following_make ( bench, 0.0, 6.0, 0.0 );

	how.targets [ 0 ] = world::cells_entity ( left );
	how.targets [ 2 ] = world::cells_entity ( right );
	how.weights [ 0 ] = 1.0f;
	how.weights [ 2 ] = 3.0f;
	world::cells_put ( in, swing, in.types.follow, how );
	world::schedule_tick ( bench.plan, in, nullptr );
	report.expect ( following_at ( bench, swing, 6.0, 0.0, 0.0 ), "two targets are followed by their weights" );

	how.amount = 0.5f;
	how.rest_place = { 0.0f, 6.0f, 0.0f };
	world::cells_put ( in, swing, in.types.follow, how );

	for ( int32_t i = 0; i < 5; i++ )
		world::schedule_tick ( bench.plan, in, nullptr );

	report.expect ( following_at ( bench, swing, 3.0, 3.0, 0.0 ), "half an amount is halfway from rest, however many ticks run" );

	how.weights [ 0 ] = 0.0f;
	how.weights [ 2 ] = 0.0f;
	world::cells_put ( in, swing, in.types.follow, how );
	world::schedule_tick ( bench.plan, in, nullptr );
	report.expect ( following_at ( bench, swing, 3.0, 3.0, 0.0 ), "with no weight at all nothing is followed" );

}

void tests::following_settles_chains_in_order ( check& report ) {

	following_bench bench;
	lathe::follow how;

	following_bench_start ( bench );

	world::world& in = bench.game;
	world::entity last = following_make ( bench, 0.0, 0.0, 0.0 );
	world::entity holder = following_make ( bench, 0.0, 0.0, 0.0 );
	world::entity hand = following_make ( bench, 0.0, 1.0, 0.0 );
	world::entity first = following_make ( bench, 5.0, 0.0, 0.0 );

	world::hierarchy_set_parent ( in, hand, holder, 0 );
	how.targets [ 0 ] = world::cells_entity ( hand );
	world::cells_put ( in, last, in.types.follow, how );
	how.targets [ 0 ] = world::cells_entity ( first );
	world::cells_put ( in, holder, in.types.follow, how );
	world::schedule_tick ( bench.plan, in, nullptr );
	report.expect ( following_at ( bench, last, 5.0, 1.0, 0.0 ), "what follows a child of a follower is right in the same tick, though it was made first" );
	report.expect ( play::following_leads ( in, last, first ) && !play::following_leads ( in, first, last ), "and it is known who leads whom" );

	how.targets [ 0 ] = world::cells_entity ( last );
	how.offsets [ 0 ] = { 1.0f, 0.0f, 0.0f };
	world::cells_put ( in, first, in.types.follow, how );
	world::schedule_tick ( bench.plan, in, nullptr );
	report.expect ( stock::abs ( world::transforms_world ( in, first ).position.x ) < 100.0, "a ring of followers ends instead of running forever" );

}

void tests::following_works_in_2d ( check& report ) {

	following_bench bench;
	lathe::follow how;

	following_bench_start ( bench );

	world::world& in = bench.game;
	world::entity mouse = world::world_create ( in );
	world::entity cat = world::world_create ( in );

	world::cells_put ( in, mouse, in.types.position_2d, lathe::vector2d { 0.0, 10.0 } );
	world::cells_put ( in, cat, in.types.position_2d, lathe::vector2d { 0.0, 0.0 } );
	how.targets [ 0 ] = world::cells_entity ( mouse );
	how.offsets [ 0 ] = { 0.0f, -4.0f, 0.0f };
	how.turn = lathe::FOLLOW_FACE;
	world::cells_put ( in, cat, in.types.follow, how );
	world::schedule_tick ( bench.plan, in, nullptr );

	stock::vector3 front = stock::rotate ( world::transforms_world ( in, cat ).rotation, { 1.0f, 0.0f, 0.0f } );

	report.expect ( following_at ( bench, cat, 0.0, 6.0, 0.0 ), "a 2D entity follows in its plane" );
	report.expect ( front.y > 0.9999f && !world::world_has ( in, cat, in.types.rotation ), "and faces with its right side, turned only in the plane" );

}

void tests::following_starts_from_here_in_the_editor ( check& report ) {

	shell_bench bench;

	shell_bench_start ( bench );

	uint64_t lamp = workshop::journal_create ( bench.doc );
	uint64_t post = workshop::journal_create ( bench.doc );
	world::world& in = *bench.doc.in;
	int32_t type = in.types.follow;
	stock::text lamp_id = stock::writer ( ).add ( "@" ).natural ( lamp ).take ( );
	stock::text post_id = stock::writer ( ).add ( "@" ).natural ( post ).take ( );

	workshop::journal_add ( bench.doc, lamp, "position" );
	workshop::journal_add ( bench.doc, post, "position" );
	workshop::journal_set ( bench.doc, lamp, "position.value", "1 5 2" );
	workshop::journal_set ( bench.doc, post, "position.value", "1 2 2" );

	workshop::action_result made = workshop::actions_command ( bench.registry, bench.at, stock::writer ( ).add ( "entity_follow turn=copy target=" ).add ( post_id ).add ( " ids=" ).add ( lamp_id ).take ( ).get ( ) );
	lathe::follow how;

	report.expect ( made.fine && world::cells_read ( in, workshop::journal_entity ( bench.doc, lamp ), type, how ), made.message.get ( ) );
	report.expect ( stock::abs ( how.offsets [ 0 ].y - 3.0f ) < 0.001f && stock::abs ( how.rest_place.y - 5.0f ) < 0.001f && how.turn == lathe::FOLLOW_COPY, "it keeps the place it has now, and its rest" );

	workshop::action_result back = workshop::actions_command ( bench.registry, bench.at, stock::writer ( ).add ( "entity_follow target=" ).add ( lamp_id ).add ( " ids=" ).add ( post_id ).take ( ).get ( ) );
	workshop::action_result none = workshop::actions_command ( bench.registry, bench.at, stock::writer ( ).add ( "entity_follow ids=" ).add ( post_id ).take ( ).get ( ) );

	report.expect ( !back.fine && back.message.find ( "moves with it" ) >= 0, "two entities cannot follow each other" );
	report.expect ( !none.fine && none.message.find ( "name a target" ) >= 0, "and something must be named the first time" );
	workshop::journal_undo ( bench.doc );
	report.expect ( !world::world_has ( in, workshop::journal_entity ( bench.doc, lamp ), type ), "one undo takes it all back" );

}

void tests::following_edits_one_target_at_a_time ( check& report ) {

	shell_bench bench;

	shell_bench_start ( bench );

	uint64_t sign = workshop::journal_create ( bench.doc );
	uint64_t post = workshop::journal_create ( bench.doc );
	uint64_t wall = workshop::journal_create ( bench.doc );
	world::world& in = *bench.doc.in;
	stock::text wall_id = stock::writer ( ).add ( "@" ).natural ( wall ).take ( );
	lathe::follow how;

	workshop::journal_set ( bench.doc, sign, "follow.targets.0", stock::writer ( ).add ( "@" ).natural ( post ).take ( ).get ( ) );
	report.expect ( workshop::journal_set ( bench.doc, sign, "follow.targets.2", wall_id.get ( ) ), "one target is set by its number" );
	report.expect ( workshop::journal_set ( bench.doc, sign, "follow.weights.2", "0.25" ), "and so is one weight" );

	world::entity one = workshop::journal_entity ( bench.doc, sign );

	report.expect ( world::cells_read ( in, one, in.types.follow, how ) && world::scene_key ( in, world::cells_link ( in, how.targets [ 0 ] ) ) == post && world::scene_key ( in, world::cells_link ( in, how.targets [ 2 ] ) ) == wall, "the other targets stay as they were" );
	report.expect ( stock::abs ( how.weights [ 2 ] - 0.25f ) < 0.0001f && stock::abs ( how.weights [ 1 ] - 1.0f ) < 0.0001f, "and so do the other weights" );
	report.expect ( !workshop::journal_set ( bench.doc, sign, "follow.targets.4", wall_id.get ( ) ), "there is no fifth target" );
	report.expect ( !workshop::journal_set ( bench.doc, sign, "follow.targets.", wall_id.get ( ) ) && !workshop::journal_set ( bench.doc, sign, "follow.targets.x", wall_id.get ( ) ), "a part is a number" );
	report.expect ( !workshop::journal_set ( bench.doc, sign, "follow.amount.0", "0.5" ), "and a single value has no parts" );
	workshop::journal_undo ( bench.doc );
	workshop::journal_undo ( bench.doc );
	report.expect ( world::cells_read ( in, workshop::journal_entity ( bench.doc, sign ), in.types.follow, how ) && !how.targets [ 2 ].valid ( ) && how.targets [ 0 ].valid ( ), "undo takes back one target alone" );

	workshop::find_target target;
	workshop::dock_layout layout;
	bool finding = false;

	workshop::dock_workspace_2d ( layout );
	bench.at.layout = &layout;
	bench.at.finding = &finding;
	bench.at.reference = &target;

	workshop::action_result picked = workshop::actions_command ( bench.registry, bench.at, stock::writer ( ).add ( "field_pick field=follow.targets.1 id=@" ).natural ( sign ).take ( ).get ( ) );

	report.expect ( picked.fine && finding && target.kind == TARGETING_ENTITY && target.field == "follow.targets.1", picked.message.get ( ) );

}
void tests::following_tests ( suite& into ) {

	into.add ( "following_keeps_its_place_beside_a_target", following_keeps_its_place_beside_a_target );
	into.add ( "following_faces_a_target", following_faces_a_target );
	into.add ( "following_goes_between_targets_and_rest", following_goes_between_targets_and_rest );
	into.add ( "following_settles_chains_in_order", following_settles_chains_in_order );
	into.add ( "following_works_in_2d", following_works_in_2d );
	into.add ( "following_starts_from_here_in_the_editor", following_starts_from_here_in_the_editor );
	into.add ( "following_edits_one_target_at_a_time", following_edits_one_target_at_a_time );

}