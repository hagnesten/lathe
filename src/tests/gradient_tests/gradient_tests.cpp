#include "tests/gradient_tests/gradient_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/picking_tests/picking_tests.h"
#include "world/ramps/ramps.h"
#include "workshop/ramping/ramping.h"
#include "workshop/views/gradient/gradient.h"
#include "workshop/views/picker/picker.h"
#include "play/drawing/drawing.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/math/scalar/scalar.h"

bool tests::gradient_near ( float a, float b ) {

	return stock::abs ( a - b ) < 0.0001f;

}

void tests::gradient_samples_between_keys ( check& report ) {

	world::ramp none;
	world::ramp two;
	float color [ 4 ] = { };

	world::ramp_sample ( none, 0.3f, color );
	report.expect ( color [ 0 ] == 1.0f && color [ 1 ] == 1.0f && color [ 2 ] == 1.0f && color [ 3 ] == 1.0f, "a gradient with no keys is white, so it changes nothing it tints" );

	two.keys = 2;
	two.at [ 0 ] = 0.8f;
	two.at [ 1 ] = 0.2f;
	two.colors [ 0 ] [ 2 ] = 1.0f;
	two.colors [ 0 ] [ 3 ] = 1.0f;
	two.colors [ 1 ] [ 0 ] = 1.0f;
	two.colors [ 1 ] [ 3 ] = 0.5f;

	world::ramp_sample ( two, 0.5f, color );
	report.expect ( gradient_near ( color [ 0 ], 0.5f ) && gradient_near ( color [ 2 ], 0.5f ) && gradient_near ( color [ 3 ], 0.75f ), "halfway between two keys mixes them evenly, whatever order the keys are stored in" );

	world::ramp_sample ( two, 0.0f, color );
	report.expect ( color [ 0 ] == 1.0f && color [ 2 ] == 0.0f, "before the first key it holds the first key's color" );

	world::ramp_sample ( two, 1.0f, color );
	report.expect ( color [ 0 ] == 0.0f && color [ 2 ] == 1.0f, "and after the last, the last's" );

	uint8_t bytes [ TYPES_GRADIENT_SIZE ] = { };
	world::ramp back;

	world::ramp_write ( two, bytes );
	world::ramp_read ( bytes, back );
	report.expect ( back.keys == 2 && back.at [ 1 ] == 0.2f && back.colors [ 1 ] [ 3 ] == 0.5f, "a gradient is the same bytes the world keeps: keys, eight places, eight colors" );

}

void tests::gradient_keys_are_added_moved_and_removed ( check& report ) {

	world::ramp made;

	workshop::ramping_start ( made );
	report.expect ( made.keys == 2 && made.at [ 0 ] == 0.0f && made.at [ 1 ] == 1.0f && made.colors [ 1 ] [ 3 ] == 1.0f, "a new gradient starts white at both ends" );

	made.colors [ 1 ] [ 1 ] = 0.0f;

	int32_t added = workshop::ramping_add ( made, 0.25f );

	report.expect ( added == 2 && made.keys == 3 && made.at [ 2 ] == 0.25f && gradient_near ( made.colors [ 2 ] [ 1 ], 0.75f ), "a key added between two takes the color the gradient already has there" );
	report.expect ( workshop::ramping_nearest ( made, 0.27f, 0.05f ) == 2 && workshop::ramping_nearest ( made, 0.6f, 0.05f ) == -1, "the nearest key within reach is found, or none" );
	report.expect ( workshop::ramping_values ( made ).starts ( "3 0.0 1.0 0.25 0.0" ), workshop::ramping_values ( made ).get ( ) );

	for ( int32_t i = 0; i < 8; i++ )
		workshop::ramping_add ( made, 0.5f );

	report.expect ( made.keys == TYPES_GRADIENT_KEYS && workshop::ramping_add ( made, 0.5f ) == -1, "a gradient holds at most eight keys" );

	workshop::ramping_remove ( made, 0 );
	report.expect ( made.keys == TYPES_GRADIENT_KEYS - 1 && made.at [ 0 ] == 1.0f && made.at [ TYPES_GRADIENT_KEYS - 1 ] == 0.0f, "removing a key moves the rest down and clears the last place" );

}

void tests::gradient_tints_particles_over_their_life ( check& report ) {

	play::drawing_emitter made;
	stock::list < graphics::mesh_item > items;
	stock::vector3d origin = { 0.0, 0.0, 0.0 };

	made.numbers [ 2 ] = 10.0f;
	made.numbers [ 3 ] = 1.0f;
	made.blend = TYPES_PARTICLES_ALPHA;
	made.end [ 3 ] = 1.0f;
	made.over_life.keys = 2;
	made.over_life.at [ 1 ] = 1.0f;
	made.over_life.colors [ 0 ] [ 0 ] = 1.0f;
	made.over_life.colors [ 0 ] [ 3 ] = 1.0f;
	made.over_life.colors [ 1 ] [ 2 ] = 1.0f;
	made.over_life.colors [ 1 ] [ 3 ] = 0.5f;
	play::drawing_emitter_spawn ( made, origin, { 0.0f, 0.0f, -1.0f }, 0.55, items );

	if ( !report.expect ( items.count ( ) == 6, "six particles are alive" ) )
		return;

	report.expect ( gradient_near ( items [ 0 ].color [ 0 ], 0.1706f ) && gradient_near ( items [ 0 ].color [ 2 ], 0.2633f ) && gradient_near ( items [ 0 ].color [ 3 ], 0.725f ), "the oldest, past half its life, is 0.45 red and 0.55 blue as light, and partly see-through" );
	report.expect ( gradient_near ( items [ 5 ].color [ 0 ], 0.89f ) && gradient_near ( items [ 5 ].color [ 2 ], 0.0039f ), "the newest is still nearly red" );

}

bool tests::gradient_read ( journal_bench& bench, uint64_t id, world::ramp& out ) {

	const uint8_t* cell = world::world_read ( bench.game, world::scenes_find ( bench.game, id ), bench.game.types.particles_3d );

	out = world::ramp ( );

	if ( !cell )
		return false;

	world::ramp_read ( cell + TYPES_PARTICLES_OVER_LIFE, out );

	return true;

}

const gui::node* tests::gradient_bar ( const workshop::shell& made ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.height == GRADIENT_BAR )
			return &one;

	return nullptr;

}

void tests::gradient_press ( workshop::shell& made, float across, float to ) {

	const gui::node* found = gradient_bar ( made );

	if ( !found )
		return;

	gui::node bar = *found;
	float y = bar.y + bar.height * 0.4f;

	shell_frame_point ( made, bar.x + bar.width * across, y, false );
	shell_frame_point ( made, bar.x + bar.width * across, y, true );
	shell_frame_point ( made, bar.x + bar.width * to, y, true );
	shell_frame_point ( made, bar.x + bar.width * to, y, false );
	shell_frame_point ( made, bar.x + bar.width * to, y, false );

}

void tests::gradient_is_edited_in_the_inspector ( check& report ) {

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

	workshop::journal_add ( bench.doc, one, "particles_3d" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	world::ramp seen;

	if ( !report.expect ( gradient_bar ( made ) && gradient_read ( bench, one, seen ) && seen.keys == 0, "particles show their color over life as a gradient bar, empty at first" ) )
		return;

	int32_t steps = bench.doc.steps.count ( );

	gradient_press ( made, 0.25f, 0.25f );
	gradient_read ( bench, one, seen );
	report.expect ( seen.keys == 2 && seen.at [ 1 ] == 1.0f && bench.doc.steps.count ( ) == steps + 1, "a click on an empty gradient starts it white at both ends, one step" );

	gradient_press ( made, 0.5f, 0.5f );
	gradient_read ( bench, one, seen );
	report.expect ( seen.keys == 3 && gradient_near ( seen.at [ 2 ], 0.5f ) && made.ramping.selected == 2 && shell_node ( made, gui::node_kind::TEXT, "Key 3 of 3" ), "a click between keys adds one there and picks it, showing its row" );

	gradient_press ( made, 0.5f, 0.75f );
	gradient_read ( bench, one, seen );
	report.expect ( gradient_near ( seen.at [ 2 ], 0.75f ) && bench.doc.steps.count ( ) == steps + 3 && bench.doc.steps.back ( ).title == "Set field" && !made.scrubbing, "dragging a key moves it, the whole drag one step" );

	const gui::node* key_swatch = nullptr;

	for ( const gui::node& node : made.ui.nodes )
		if ( node.kind == gui::node_kind::SWATCH )
			key_swatch = &node;

	if ( !report.expect ( key_swatch != nullptr, "the picked key shows its color" ) )
		return;

	gui::node swatch = *key_swatch;

	shell_frame_at ( made, &swatch, false );
	shell_frame_at ( made, &swatch, true );
	shell_frame_at ( made, &swatch, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* square = picking_part ( made, PICKER_SQUARE, 0 );

	if ( !report.expect ( square && made.picking.key.ends ( "#2" ), made.picking.key.get ( ) ) )
		return;

	picking_drag ( made, square, 0.5f, 0.5f );
	gradient_read ( bench, one, seen );
	report.expect ( gradient_near ( seen.colors [ 2 ] [ 0 ], 0.5f ) && gradient_near ( seen.colors [ 2 ] [ 1 ], 0.25f ) && seen.colors [ 0 ] [ 1 ] == 1.0f && bench.doc.steps.count ( ) == steps + 4, "the key's color is picked like any color, one step, leaving the other keys" );

	shell_click ( made, gui::node_kind::BUTTON, "Remove key" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	gradient_read ( bench, one, seen );
	report.expect ( seen.keys == 2 && seen.colors [ 1 ] [ 1 ] == 1.0f && bench.doc.steps.count ( ) == steps + 5 && journal_text ( bench ).find ( "particles_3d.color_over_life 2 0.0 1.0" ) >= 0, journal_text ( bench ).get ( ) );

	workshop::shell_act ( made, "edit_undo" );
	gradient_read ( bench, one, seen );
	report.expect ( seen.keys == 3, "and undo brings the removed key back" );

}

void tests::gradient_shows_while_playing ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	stock::list < code::module_entry > none;
	fonts::face font;

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	at.modules = &none;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, one, "particles_3d" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	workshop::shell_act ( made, "play_start" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	int32_t swatches = 0;

	for ( const gui::node& node : made.ui.nodes )
		if ( node.kind == gui::node_kind::SWATCH )
			swatches++;

	report.expect ( made.play.playing, "the game plays" );
	report.expect ( gradient_bar ( made ) != nullptr, "while it plays, the color over life still shows as a gradient bar, not as numbers" );
	report.expect ( swatches >= 2, "and the start and end colors show their swatches beside their numbers" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Add" ) != nullptr, "a named choice shows its name, not its number" );

	workshop::shell_play ( made, false );

}

void tests::gradient_tests ( suite& into ) {

	into.add ( "gradient_samples_between_keys", gradient_samples_between_keys );
	into.add ( "gradient_keys_are_added_moved_and_removed", gradient_keys_are_added_moved_and_removed );
	into.add ( "gradient_tints_particles_over_their_life", gradient_tints_particles_over_their_life );
	into.add ( "gradient_shows_while_playing", gradient_shows_while_playing );
	into.add ( "gradient_is_edited_in_the_inspector", gradient_is_edited_in_the_inspector );

}