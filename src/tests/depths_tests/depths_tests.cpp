#include "tests/depths_tests/depths_tests.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "code/reflect/model/model.h"
#include "workshop/actions/actions.h"
#include "workshop/journal/journal.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::depths_bench_start ( depths_bench& bench ) {

	world::world_start ( bench.game );
	bench.frame.scale = 10.0f;
	bench.frame.width = 100.0f;
	bench.frame.height = 100.0f;

}

world::entity tests::depths_box ( depths_bench& bench, double x, double y, double z ) {

	world::entity one = drawing_entity ( bench.game, x, y, z );

	world::cells_put ( bench.game, one, bench.game.types.shape_2d, lathe::shape_2d ( ) );

	return one;

}

void tests::depths_set ( depths_bench& bench, world::entity one, int32_t layer, lathe::vector2 axis, lathe::vector2 foot, bool together ) {

	lathe::order_2d order;

	order.layer = layer;
	order.axis = axis;
	order.foot = foot;
	order.together = together;
	world::cells_put ( bench.game, one, bench.game.types.order_2d, order );

}

bool tests::depths_drawn ( check& report, depths_bench& bench, const world::entity* wanted, int32_t count, const char* what ) {

	play::lineup_update ( bench.kept, bench.game, bench.frame );
	bench.game.tick++;

	bool same = bench.kept.items.count ( ) == count;

	for ( int32_t i = 0; same && i < count; i++ )
		same = bench.kept.items [ i ].drawn.one == wanted [ i ];

	return report.expect ( same, what );

}

void tests::depths_layers_draw_over_any_depth ( check& report ) {

	depths_bench bench;

	depths_bench_start ( bench );

	world::entity near = depths_box ( bench, 0.0, 0.0, 5.0 );
	world::entity far = depths_box ( bench, 0.0, 0.0, -5.0 );
	world::entity holder = drawing_entity ( bench.game, 0.0, 0.0, 0.0 );
	const world::entity plain [ 2 ] = { far, near };
	const world::entity raised [ 2 ] = { near, far };

	depths_drawn ( report, bench, plain, 2, "with no layers the nearer box draws last" );
	depths_set ( bench, far, 1, { }, { }, false );
	depths_drawn ( report, bench, raised, 2, "a box on a higher layer draws over a nearer one" );
	world::hierarchy_set_parent ( bench.game, near, holder, 0 );
	depths_set ( bench, holder, 2, { }, { }, false );
	depths_drawn ( report, bench, plain, 2, "a parent's layer lifts what is under it" );
	depths_set ( bench, near, -3, { }, { }, false );
	depths_drawn ( report, bench, raised, 2, "and a child's own adds to it" );
	world::world_remove ( bench.game, holder, bench.game.types.order_2d );
	world::world_remove ( bench.game, near, bench.game.types.order_2d );
	world::world_remove ( bench.game, far, bench.game.types.order_2d );
	depths_drawn ( report, bench, plain, 2, "with the layers taken off, depth decides again" );

}

void tests::depths_an_axis_puts_what_stands_lower_in_front ( check& report ) {

	depths_bench bench;

	depths_bench_start ( bench );

	world::entity yard = drawing_entity ( bench.game, 0.0, 0.0, 0.0 );
	world::entity low = depths_box ( bench, 0.0, -2.0, 0.0 );
	world::entity high = depths_box ( bench, 0.0, 2.0, 0.0 );
	world::entity tree = depths_box ( bench, 0.0, 1.0, 0.0 );
	const world::entity before [ 3 ] = { low, high, tree };
	const world::entity leaning [ 3 ] = { high, tree, low };
	const world::entity footed [ 3 ] = { high, low, tree };

	world::hierarchy_set_parent ( bench.game, low, yard, 0 );
	world::hierarchy_set_parent ( bench.game, high, yard, 1 );
	world::hierarchy_set_parent ( bench.game, tree, yard, 2 );
	depths_drawn ( report, bench, before, 3, "without an axis, equal depths draw in the order they were made" );
	depths_set ( bench, yard, 0, { 0.0f, 1.0f }, { }, false );
	depths_drawn ( report, bench, leaning, 3, "an axis on the parent draws what stands lower in front" );
	depths_set ( bench, tree, 0, { }, { 0.0f, -4.0f }, false );
	depths_drawn ( report, bench, footed, 3, "and goes by the foot of a tall thing, not its middle" );

	const double under [ 3 ] = { 0.0, -9.0, 0.0 };

	stock::bytes_copy ( world::world_write ( bench.game, high, bench.game.types.position ), under, 24 );

	const world::entity walked [ 3 ] = { low, tree, high };

	depths_drawn ( report, bench, walked, 3, "a thing that walks down comes to the front" );

}

void tests::depths_a_group_draws_as_one ( check& report ) {

	depths_bench bench;

	depths_bench_start ( bench );

	world::entity hero = depths_box ( bench, 0.0, 0.0, 0.0 );
	world::entity cape = depths_box ( bench, 0.0, 0.0, -0.5 );
	world::entity sword = depths_box ( bench, 0.0, 0.0, 0.5 );
	world::entity wall = depths_box ( bench, 0.0, 0.0, 0.2 );
	const world::entity apart [ 4 ] = { cape, hero, wall, sword };
	const world::entity whole [ 4 ] = { cape, hero, sword, wall };
	const world::entity inner [ 4 ] = { sword, cape, hero, wall };
	const world::entity lifted [ 4 ] = { wall, sword, cape, hero };

	world::hierarchy_set_parent ( bench.game, cape, hero, 0 );
	world::hierarchy_set_parent ( bench.game, sword, hero, 1 );
	depths_drawn ( report, bench, apart, 4, "parts of a figure draw among other things by their own depth" );
	depths_set ( bench, hero, 0, { }, { }, true );
	depths_drawn ( report, bench, whole, 4, "drawn together, nothing comes between them" );
	depths_set ( bench, sword, -1, { }, { }, false );
	depths_drawn ( report, bench, inner, 4, "a layer inside a group orders only the group" );
	depths_set ( bench, hero, 1, { }, { }, true );
	depths_drawn ( report, bench, lifted, 4, "and the group's own layer moves all of it" );

}

void tests::depths_the_kept_list_matches_a_fresh_one ( check& report ) {

	depths_bench bench;
	stock::random_state dice = stock::random_seeded ( 26 );
	stock::list < world::entity > made;
	int32_t wrong = 0;

	depths_bench_start ( bench );

	for ( int32_t i = 0; i < DEPTHS_TEST_ENTITIES; i++ ) {

		made.push ( depths_box ( bench, stock::random_between ( dice, -4.0f, 4.0f ), stock::random_between ( dice, -4.0f, 4.0f ), i % 3 ) );

		if ( i > 8 )
			world::hierarchy_set_parent ( bench.game, made [ i ], made [ static_cast < int32_t > ( stock::random_below ( dice, 8 ) ) ], i );

	}

	for ( int32_t round = 0; round < DEPTHS_TEST_ROUNDS; round++ ) {

		world::entity one = made [ static_cast < int32_t > ( stock::random_below ( dice, DEPTHS_TEST_ENTITIES ) ) ];
		uint32_t what = stock::random_below ( dice, 4 );
		const double moved [ 3 ] = { 0.0, stock::random_between ( dice, -4.0f, 4.0f ), static_cast < double > ( stock::random_below ( dice, 3 ) ) };

		if ( what == 0 )
			world::world_remove ( bench.game, one, bench.game.types.order_2d );
		else if ( what == 1 )
			stock::bytes_copy ( world::world_write ( bench.game, one, bench.game.types.position ), moved, 24 );
		else
			depths_set ( bench, one, static_cast < int32_t > ( stock::random_below ( dice, 5 ) ) - 2, { 0.0f, what == 2 ? 1.0f : 0.0f }, { 0.0f, stock::random_between ( dice, -1.0f, 1.0f ) }, stock::random_below ( dice, 3 ) == 0 );

		play::lineup_state fresh;

		play::lineup_update ( bench.kept, bench.game, bench.frame );
		play::lineup_update ( fresh, bench.game, bench.frame );
		bench.game.tick++;

		bool same = bench.kept.items.count ( ) == fresh.items.count ( );

		for ( int32_t i = 0; same && i < fresh.items.count ( ); i++ )
			same = bench.kept.items [ i ].drawn.one == fresh.items [ i ].drawn.one;

		wrong += same ? 0 : 1;

	}

	report.expect ( wrong == 0, stock::writer ( ).add ( "after each of " ).number ( DEPTHS_TEST_ROUNDS ).add ( " changes the list kept from before is in the order of one made anew; wrong: " ).number ( wrong ).take ( ).get ( ) );

}

void tests::depths_actions_move_the_selection_a_layer ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	lathe::order_2d order;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	for ( int32_t i = 0; i < 2; i++ )
		at.selection.push ( workshop::actions_id ( workshop::actions_command ( registry, at, "entity_create_2d kind=box" ).value.get ( ) ) );

	int32_t steps = bench.doc.at;
	world::entity first = workshop::journal_entity ( bench.doc, at.selection [ 0 ] );
	world::entity second = workshop::journal_entity ( bench.doc, at.selection [ 1 ] );

	report.expect ( workshop::actions_command ( registry, at, "entity_front" ).fine && bench.doc.at == steps + 1, "drawing the selection nearer is one step" );
	world::cells_read ( bench.game, first, bench.game.types.order_2d, order );
	report.same ( order.layer, 1, "the first box is on layer 1" );
	world::cells_read ( bench.game, second, bench.game.types.order_2d, order );
	report.same ( order.layer, 1, "and so is the second" );
	workshop::actions_command ( registry, at, stock::writer ( ).add ( "entity_behind ids=@" ).natural ( at.selection [ 1 ] ).take ( ).get ( ) );
	world::cells_read ( bench.game, second, bench.game.types.order_2d, order );
	report.same ( order.layer, 0, "one named by id moves back alone" );
	workshop::journal_undo ( bench.doc );
	workshop::journal_undo ( bench.doc );
	report.expect ( !world::world_has ( bench.game, first, bench.game.types.order_2d ) && !world::world_has ( bench.game, second, bench.game.types.order_2d ), "and two undos leave no trace of it" );
	report.expect ( !workshop::actions_command ( registry, at, "entity_front ids=@5" ).fine, "an entity that is not there is refused" );

}

void tests::depths_types_match_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::order_2d order;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const world::type_record* record = world::types_at ( game.types, game.types.order_2d );
	int32_t found = code::model_find_type ( mirror, stock::text ( "lathe::order_2d" ), stock::text ( ) );

	report.expect ( record && record->size == static_cast < int32_t > ( sizeof ( order ) ) && stock::bytes_equal ( record->defaults.data ( ), &order, sizeof ( order ) ) && found >= 0 && mirror.types [ found ].fields.count ( ) == record->fields.count ( ), "order_2d has the same size, defaults and fields in the engine, the SDK and the generator" );

}

void tests::depths_tests ( suite& into ) {

	into.add ( "depths_layers_draw_over_any_depth", depths_layers_draw_over_any_depth );
	into.add ( "depths_an_axis_puts_what_stands_lower_in_front", depths_an_axis_puts_what_stands_lower_in_front );
	into.add ( "depths_a_group_draws_as_one", depths_a_group_draws_as_one );
	into.add ( "depths_the_kept_list_matches_a_fresh_one", depths_the_kept_list_matches_a_fresh_one );
	into.add ( "depths_actions_move_the_selection_a_layer", depths_actions_move_the_selection_a_layer );
	into.add ( "depths_types_match_the_sdk", depths_types_match_the_sdk );

}