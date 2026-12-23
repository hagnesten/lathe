#include "tests/ribbons_tests/ribbons_tests.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "code/reflect/model/model.h"
#include "play/lineup/lineup.h"
#include "play/outlining/outlining.h"
#include "workshop/actions/actions.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

float tests::ribbons_area ( const stock::list < play::ribbon_corner >& corners ) {

	float whole = 0.0f;

	for ( int32_t i = 0; i + 2 < corners.count ( ); i += 3 ) {

		stock::vector2 a = corners [ i + 1 ].at - corners [ i ].at;
		stock::vector2 b = corners [ i + 2 ].at - corners [ i ].at;

		whole += stock::abs ( a.x * b.y - a.y * b.x ) * 0.5f;

	}

	return whole;

}

bool tests::ribbons_looks_inside ( const stock::list < play::ribbon_corner >& corners ) {

	for ( const play::ribbon_corner& one : corners )
		if ( !( one.look.x >= 0.0f && one.look.x <= 1.0f && one.look.y >= 0.0f && one.look.y <= 1.0f ) )
			return false;

	return corners.count ( ) % 3 == 0;

}

void tests::ribbons_edges_repeat_along_the_line ( check& report ) {

	stock::list < stock::vector2 > line;
	stock::list < play::ribbon_corner > made;
	lathe::ribbon_2d look;

	line.push ( { 0.0f, 0.0f } );
	line.push ( { 5.0f, 0.0f } );
	look.width = 1.0f;
	look.length = 2.0f;
	look.outside = 1.0f;
	play::ribbons_edge ( line, false, look, made );
	report.expect ( made.count ( ) == 18 && drawing_near ( ribbons_area ( made ), 5.0f ) && ribbons_looks_inside ( made ), "five units take a picture two long three times" );

	if ( made.count ( ) != 18 )
		return;

	report.expect ( drawing_near ( made [ 13 ].look.x, 0.5f ) && drawing_near ( made [ 13 ].at.x, 5.0f ), "the last one cut in half" );
	report.expect ( drawing_near ( made [ 2 ].at.y, 1.0f ) && made [ 2 ].look.y == 0.0f && drawing_near ( made [ 0 ].at.y, 0.0f ), "ground drawn from left to right has its picture's top above it" );
	made.clear ( );
	look.fits = true;
	play::ribbons_edge ( line, false, look, made );
	report.expect ( made.count ( ) == 18 && drawing_near ( made [ 13 ].look.x, 1.0f ), "or stretched to end with a whole one" );
	line.clear ( );
	line.push ( { 0.0f, 0.0f } );
	line.push ( { 4.0f, 0.0f } );
	line.push ( { 4.0f, 4.0f } );
	line.push ( { 0.0f, 4.0f } );
	made.clear ( );
	look.fits = false;
	look.length = 4.0f;
	play::ribbons_edge ( line, true, look, made );
	report.expect ( made.count ( ) == 24 && drawing_near ( ribbons_area ( made ), 20.0f ), "round a square the corners are mitered, with no gap and no overlap" );
	look.outside = 0.0f;
	made.clear ( );
	play::ribbons_edge ( line, true, look, made );
	report.expect ( drawing_near ( ribbons_area ( made ), 12.0f ), "and all of it can lie inside" );

}

void tests::ribbons_fill_covers_the_inside_once ( check& report ) {

	stock::random_state dice = stock::random_seeded ( 31 );
	const play::ribbon_window all = { { -1000.0f, -1000.0f }, { 1000.0f, 1000.0f } };
	int32_t wrong = 0;

	for ( int32_t i = 0; i < RIBBONS_TEST_ROUNDS; i++ ) {

		stock::list < stock::vector2 > line;
		stock::list < play::ribbon_corner > made;
		int32_t count = 3 + i % 20;
		float whole = 0.0f;

		for ( int32_t k = 0; k < count; k++ ) {

			float turn = static_cast < float > ( k ) * 6.2831853f / static_cast < float > ( count );
			float reach = stock::random_between ( dice, 2.0f, 9.0f );

			line.push ( { stock::cos ( turn ) * reach, stock::sin ( turn ) * reach } );

		}

		for ( int32_t k = 0; k < count; k++ ) {

			stock::vector2 a = line [ k ];
			stock::vector2 b = line [ ( k + 1 ) % count ];

			whole += ( a.x * b.y - a.y * b.x ) * 0.5f;

		}

		play::ribbons_fill ( line, stock::random_between ( dice, 0.7f, 6.0f ), all, made );
		wrong += ribbons_looks_inside ( made ) && stock::abs ( ribbons_area ( made ) - whole ) <= whole * 2.0e-3f ? 0 : 1;

	}

	report.expect ( wrong == 0, stock::writer ( ).add ( "every star is filled exactly, hollows left out; wrong of " ).number ( RIBBONS_TEST_ROUNDS ).add ( ": " ).number ( wrong ).take ( ).get ( ) );

	stock::list < stock::vector2 > field;
	stock::list < play::ribbon_corner > near;

	field.push ( { -500.0f, -500.0f } );
	field.push ( { 500.0f, -500.0f } );
	field.push ( { 500.0f, 500.0f } );
	field.push ( { -500.0f, 500.0f } );
	play::ribbons_fill ( field, 1.0f, { { -4.5f, -4.5f }, { 4.5f, 4.5f } }, near );
	report.same ( near.count ( ), 600, "of a large field only the hundred tiles in view are made" );

}

void tests::ribbons_follow_the_outline_drawn ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	play::drawing_frame view;
	play::ribbon_mesh fill;
	play::ribbon_mesh edge;
	play::lineup_state kept;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;

	workshop::action_result made = workshop::actions_command ( registry, at, "outline_add" );
	uint64_t id = workshop::actions_id ( made.value.get ( ) );
	stock::writer line;

	line.add ( "outline_ribbon edge=grass.png fill=dirt.png width=0.25 tile=0.5 id=@" ).natural ( id );
	report.expect ( workshop::actions_command ( registry, at, line.get ( ) ).fine, "an outline is dressed" );
	report.expect ( !workshop::actions_command ( registry, at, stock::writer ( ).add ( "outline_ribbon id=@" ).natural ( id ).get ( ) ).fine, "with no picture named nothing is done" );

	world::entity one = workshop::journal_entity ( bench.doc, id );

	view.scale = 10.0f;
	view.width = 200.0f;
	view.height = 100.0f;
	report.expect ( play::ribbons_meshes ( bench.game, play::drawing_item_of ( bench.game, one ), view, fill, edge ) && fill.shown.count >= 24 && edge.shown.count >= 24, "its inside and its edge are drawn" );
	report.expect ( stock::equal ( fill.shown.path, "dirt.png" ) && stock::equal ( edge.shown.path, "grass.png" ), "each with its own picture" );

	bool inside = true;

	for ( int32_t i = 0; i < fill.shown.count; i++ )
		inside = inside && fill.shown.points [ i * 2 ] >= 89.0f && fill.shown.points [ i * 2 ] <= 111.0f && fill.shown.points [ i * 2 + 1 ] >= 39.0f && fill.shown.points [ i * 2 + 1 ] <= 61.0f;

	report.expect ( inside, "where the outline is on the screen" );
	play::lineup_update ( kept, bench.game, view );
	report.expect ( kept.spans.count ( ) == 1 && kept.spans [ 0 ].way == play::lineup_way::RIBBONS, "and it has its place in the drawing order" );

}

void tests::ribbons_round_outlines_pass_their_points ( check& report ) {

	stock::list < stock::vector2 > line;
	const stock::vector2 points [ 4 ] = { { 0.0f, 0.0f }, { 2.0f, 1.0f }, { 4.0f, 0.0f }, { 6.0f, 2.0f } };

	for ( stock::vector2 point : points )
		line.push ( point );

	play::outlining_round ( line, false );
	report.same ( line.count ( ), 3 * OUTLINING_ROUND + 1, "every side is bent in steps" );

	bool passes = line.count ( ) == 3 * OUTLINING_ROUND + 1;
	bool smooth = true;

	for ( int32_t i = 0; passes && i < 4; i++ )
		passes = stock::length ( line [ i * OUTLINING_ROUND ] - points [ i ] ) < 1.0e-4f;

	for ( int32_t i = 1; i + 1 < line.count ( ); i++ ) {

		stock::vector2 a = stock::normalize ( line [ i ] - line [ i - 1 ] );
		stock::vector2 b = stock::normalize ( line [ i + 1 ] - line [ i ] );

		smooth = smooth && a.x * b.x + a.y * b.y > 0.85f;

	}

	report.expect ( passes && smooth, "through the points themselves, with no sharp corner left" );

}

void tests::ribbons_types_match_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::ribbon_2d look;
	lathe::outline_2d outline;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const world::type_record* record = world::types_at ( game.types, game.types.ribbon_2d );
	const world::type_record* line = world::types_at ( game.types, game.types.outline_2d );
	int32_t found = code::model_find_type ( mirror, stock::text ( "lathe::ribbon_2d" ), stock::text ( ) );

	report.expect ( record && record->size == static_cast < int32_t > ( sizeof ( look ) ) && stock::bytes_equal ( record->defaults.data ( ), &look, sizeof ( look ) ) && found >= 0 && mirror.types [ found ].fields.count ( ) == record->fields.count ( ), "ribbon_2d has the same size, defaults and fields in the engine, the SDK and the generator" );
	report.expect ( line && line->size == static_cast < int32_t > ( sizeof ( outline ) ) && stock::bytes_equal ( line->defaults.data ( ), &outline, sizeof ( outline ) ), "and outline_2d kept its size with round in it" );

}

void tests::ribbons_tests ( suite& into ) {

	into.add ( "ribbons_edges_repeat_along_the_line", ribbons_edges_repeat_along_the_line );
	into.add ( "ribbons_fill_covers_the_inside_once", ribbons_fill_covers_the_inside_once );
	into.add ( "ribbons_follow_the_outline_drawn", ribbons_follow_the_outline_drawn );
	into.add ( "ribbons_round_outlines_pass_their_points", ribbons_round_outlines_pass_their_points );
	into.add ( "ribbons_types_match_the_sdk", ribbons_types_match_the_sdk );

}