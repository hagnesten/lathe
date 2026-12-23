#include "tests/curve_tests/curve_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/bending/bending.h"
#include "workshop/views/curve/curve.h"
#include "fonts/builtin/pixel/pixel.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"

void tests::curve_passes_its_keys_smoothly ( check& report ) {

	world::curve one;

	report.close ( world::curve_sample ( one, 0.3f ), 1.0, 0.0, "a curve with no keys is 1 everywhere" );
	one.keys = 1;
	one.level [ 0 ] = 0.4f;
	report.close ( world::curve_sample ( one, 0.9f ), 0.4, 1e-7, "one key holds its level" );
	one.keys = 2;
	one.at [ 1 ] = 1.0f;
	one.level [ 0 ] = 1.0f;
	report.close ( world::curve_sample ( one, 0.25f ), 0.75, 1e-6, "two keys are joined by a straight line" );
	one.keys = 4;

	const float at [ 4 ] = { 0.2f, 0.4f, 0.6f, 1.0f };
	const float level [ 4 ] = { 0.0f, 1.0f, 1.0f, 3.0f };

	for ( int32_t i = 0; i < 4; i++ ) {

		one.at [ i ] = at [ i ];
		one.level [ i ] = level [ i ];

	}

	report.close ( world::curve_sample ( one, 0.0f ), 0.0, 0.0, "before its first key a curve holds that key's level" );
	report.close ( world::curve_sample ( one, 0.5f ), 1.0, 1e-6, "between two equal keys it stays level, without a bump" );
	report.close ( world::curve_sample ( one, 0.3f ), 0.625, 1e-5, "leaving at a slope of 5 and landing flat, it is at 0.625 halfway" );

	bool kept = true;
	float last = -1.0f;

	for ( int32_t i = 0; i <= 200; i++ ) {

		float next = world::curve_sample ( one, static_cast < float > ( i ) / 200.0f );

		kept = kept && next >= last - 1e-6f;
		last = next;

	}

	report.expect ( kept && last == 3.0f, "and keys that never fall make a curve that never falls" );

	uint8_t bytes [ TYPES_CURVE_SIZE ] = { };
	world::curve back;

	world::curve_write ( one, bytes );
	world::curve_read ( bytes, back );
	report.expect ( back.keys == 4 && back.at [ 2 ] == 0.6f && back.level [ 3 ] == 3.0f, "a curve is kept whole in a component" );

}

void tests::curve_is_read_by_game_code ( check& report ) {

	lathe::curve falling;

	report.close ( lathe::curve_level ( falling, 0.5f ), 1.0, 0.0, "a curve without keys reads as 1" );
	falling.keys = 3;
	falling.at [ 0 ] = 1.0f;
	falling.at [ 1 ] = 0.0f;
	falling.at [ 2 ] = 0.5f;
	falling.level [ 0 ] = -1.0f;
	falling.level [ 1 ] = 1.0f;
	report.close ( lathe::curve_level ( falling, 0.25f ), 0.5, 1e-6, "keys in any order make the same line" );
	report.close ( lathe::curve_level ( falling, 0.75f ), -0.5, 1e-6, "which goes on below zero" );
	report.close ( lathe::curve_level ( falling, 7.0f ), -1.0, 0.0, "past the last key it holds that key's level" );
	falling.keys = 40;
	report.close ( lathe::curve_level ( falling, 1.0f ), -1.0, 0.0, "a count above eight reads eight keys" );

	lathe::gradient burning;
	lathe::vector4 color = lathe::gradient_color ( burning, 0.5f );

	report.expect ( color.x == 1.0f && color.y == 1.0f && color.z == 1.0f && color.w == 1.0f, "a gradient without keys reads as white" );
	burning.keys = 2;
	burning.at [ 0 ] = 0.25f;
	burning.at [ 1 ] = 0.75f;
	burning.colors [ 0 ] = { 1.0f, 0.5f, 0.0f, 1.0f };
	burning.colors [ 1 ] = { 0.0f, 0.5f, 1.0f, 0.0f };
	color = lathe::gradient_color ( burning, 0.375f );
	report.expect ( color.x == 0.75f && color.y == 0.5f && color.z == 0.25f && color.w == 0.75f, "a quarter of the way between two keys it is a quarter of the way between their colors" );
	color = lathe::gradient_color ( burning, 0.0f );
	report.expect ( color.x == 1.0f && color.z == 0.0f, "before the first key it holds that key's color" );

}

bool tests::curve_look ( journal_bench& bench, uint64_t id, world::curve& out ) {

	const uint8_t* cell = world::world_read ( bench.game, world::scenes_find ( bench.game, id ), bench.game.types.sound_3d );

	if ( !cell )
		return false;

	world::curve_read ( cell + TYPES_SOUND_3D_LEVELS, out );

	return true;

}

const gui::node* tests::curve_graph ( const workshop::shell& made ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.height == CURVE_TALL )
			return &one;

	return nullptr;

}

void tests::curve_drag ( workshop::shell& made, float at, float level, float to_at, float to_level ) {

	const gui::node* found = curve_graph ( made );

	if ( !found )
		return;

	workshop::curve_box box = workshop::views_curve_box ( world::curve ( ), found->x, found->y, found->width, found->height );

	shell_frame_point ( made, box.across ( at ), box.down ( level ), false );
	shell_frame_point ( made, box.across ( at ), box.down ( level ), true );
	shell_frame_point ( made, box.across ( to_at ), box.down ( to_level ), true );
	shell_frame_point ( made, box.across ( to_at ), box.down ( to_level ), false );
	shell_frame_point ( made, box.across ( to_at ), box.down ( to_level ), false );

}

void tests::curve_is_edited_in_the_inspector ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, one, "sound_3d" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	world::curve seen;

	if ( !report.expect ( curve_graph ( made ) && curve_look ( bench, one, seen ) && seen.keys == 0, "a sound shows its levels as a graph, with no keys at first" ) )
		return;

	int32_t steps = bench.doc.steps.count ( );

	curve_drag ( made, 0.25f, 0.5f, 0.25f, 0.5f );
	curve_look ( bench, one, seen );
	report.expect ( seen.keys == 2 && seen.level [ 0 ] == 1.0f && seen.at [ 1 ] == 1.0f && seen.level [ 1 ] == 0.0f && bench.doc.steps.count ( ) == steps + 1, "a click on an empty graph starts it as a line from full to nothing, one step" );
	curve_drag ( made, 0.5f, 0.25f, 0.5f, 0.25f );
	curve_look ( bench, one, seen );
	report.expect ( seen.keys == 3 && stock::abs ( seen.at [ 2 ] - 0.5f ) < 0.003f && stock::abs ( seen.level [ 2 ] - 0.25f ) < 0.003f && shell_node ( made, gui::node_kind::BUTTON, "Remove key" ), "a click on it adds a key there and shows the key's row" );
	curve_drag ( made, 0.5f, 0.25f, 0.75f, 0.5f );
	curve_look ( bench, one, seen );
	report.expect ( stock::abs ( seen.at [ 2 ] - 0.75f ) < 0.003f && stock::abs ( seen.level [ 2 ] - 0.5f ) < 0.003f && bench.doc.steps.count ( ) == steps + 3, "a drag moves the key both ways, one step" );

	const gui::node* graph = curve_graph ( made );
	const gui::node* removing = shell_node ( made, gui::node_kind::BUTTON, "Remove key" );

	report.expect ( graph && removing && stock::abs ( graph->x + graph->width - removing->x - removing->width ) <= 0.5f && removing->height == made.look.control_height, "the key's row ends where the graph does and is one control high" );
	shell_click ( made, gui::node_kind::BUTTON, "Remove key" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	curve_look ( bench, one, seen );
	report.expect ( seen.keys == 2 && journal_text ( bench ).find ( "sound_3d.levels 2 0.0 1.0" ) >= 0, "its button removes it" );
	workshop::shell_act ( made, "edit_undo" );
	curve_look ( bench, one, seen );
	report.expect ( seen.keys == 3, "and undo brings it back" );

}

void tests::curve_reaches_below_zero ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, one, "sound_3d" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	workshop::shell_act ( made, workshop::action_line ( "field_set" ).entity ( "id", one ).text ( "field", "sound_3d.levels" ).text ( "values", "3 0.0 0.5 1.0 0.0 0.0 0.0 0.0 0.0 2.0 -2.0 1.0 0.0 0.0 0.0 0.0 0.0" ).take ( ).get ( ) );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	world::curve seen;
	const gui::node* graph = curve_graph ( made );

	if ( !report.expect ( graph && curve_look ( bench, one, seen ) && seen.keys == 3 && seen.level [ 1 ] == -2.0f, "a sound's levels go below zero" ) )
		return;

	workshop::curve_box box = workshop::views_curve_box ( seen, graph->x, graph->y, graph->width, graph->height );

	report.expect ( box.down ( 2.0f ) == box.y && box.down ( -2.0f ) == box.y + box.height && box.down ( 0.0f ) == box.y + box.height * 0.5f, "the graph runs from the lowest key to the highest, with zero between them" );

	float across = box.across ( 0.5f );

	shell_frame_point ( made, across, box.down ( -2.0f ), false );
	shell_frame_point ( made, across, box.down ( -2.0f ), true );

	for ( int32_t i = 0; i < 4; i++ )
		shell_frame_point ( made, across, box.down ( 1.0f ), true );

	curve_look ( bench, one, seen );
	report.expect ( stock::abs ( seen.level [ 1 ] - 1.0f ) < 0.03f, "the lowest key stays under the pointer while it is dragged up" );
	shell_frame_point ( made, across, box.down ( 1.0f ), false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	curve_look ( bench, one, seen );
	report.expect ( stock::abs ( seen.level [ 1 ] - 1.0f ) < 0.03f && workshop::bending_bottom ( seen ) == 0.0f, "and is there when the button is let go, the graph starting at zero again" );

}

void tests::curve_tests ( suite& into ) {

	into.add ( "curve_passes_its_keys_smoothly", curve_passes_its_keys_smoothly );
	into.add ( "curve_is_read_by_game_code", curve_is_read_by_game_code );
	into.add ( "curve_reaches_below_zero", curve_reaches_below_zero );
	into.add ( "curve_is_edited_in_the_inspector", curve_is_edited_in_the_inspector );

}