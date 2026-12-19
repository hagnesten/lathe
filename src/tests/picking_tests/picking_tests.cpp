#include "tests/picking_tests/picking_tests.h"
#include "tests/journal_tests/journal_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "workshop/picking/picking.h"
#include "workshop/views/picker/picker.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::picking_turns_shades_into_colors_and_hex ( check& report ) {

	float rgb [ 3 ] = { };
	workshop::color_picking state;

	workshop::picking_to_rgb ( 0.0f, 1.0f, 1.0f, rgb );
	report.expect ( rgb [ 0 ] == 1.0f && rgb [ 1 ] == 0.0f && rgb [ 2 ] == 0.0f, "hue nought is red" );

	workshop::picking_to_rgb ( 0.5f, 1.0f, 1.0f, rgb );
	report.expect ( rgb [ 0 ] == 0.0f && rgb [ 1 ] == 1.0f && rgb [ 2 ] == 1.0f, "half way round is cyan" );

	workshop::picking_to_rgb ( 1.0f / 3.0f, 0.5f, 0.5f, rgb );
	report.expect ( stock::abs ( rgb [ 0 ] - 0.25f ) < 0.0001f && stock::abs ( rgb [ 1 ] - 0.5f ) < 0.0001f && stock::abs ( rgb [ 2 ] - 0.25f ) < 0.0001f, "a third round at half shade and half value is a dull green" );

	float orange [ 3 ] = { 1.0f, 0.5f, 0.0f };

	workshop::picking_from_rgb ( orange, state );
	report.expect ( stock::abs ( state.hue - 1.0f / 12.0f ) < 0.0001f && state.saturation == 1.0f && state.value == 1.0f, "and orange reads back as a twelfth round, full shade and value" );

	float gray [ 3 ] = { 0.4f, 0.4f, 0.4f };

	workshop::picking_from_rgb ( gray, state );
	report.expect ( stock::abs ( state.hue - 1.0f / 12.0f ) < 0.0001f && state.saturation == 0.0f && stock::abs ( state.value - 0.4f ) < 0.0001f, "a gray keeps the hue it had, so dragging back out of gray does not jump to red" );

	double rgba [ 4 ] = { 1.0, 0.5, 0.0, 0.25 };
	double read [ 4 ] = { };

	report.expect ( workshop::picking_hex ( rgba ) == "#ff800040", workshop::picking_hex ( rgba ).get ( ) );
	report.expect ( workshop::picking_read_hex ( stock::text ( "#336699" ), read ) && read [ 0 ] == 51.0 / 255.0 && read [ 1 ] == 102.0 / 255.0 && read [ 2 ] == 153.0 / 255.0 && read [ 3 ] == 1.0, "six hex digits read as red, green and blue, fully seen" );
	report.expect ( workshop::picking_read_hex ( stock::text ( "FF000080" ), read ) && read [ 0 ] == 1.0 && read [ 3 ] == 128.0 / 255.0, "eight read alpha too, with or without the # and in either case" );
	report.expect ( !workshop::picking_read_hex ( stock::text ( "#12" ), read ) && !workshop::picking_read_hex ( stock::text ( "#12345g" ), read ) && !workshop::picking_read_hex ( stock::text ( "" ), read ), "anything else is refused" );

	double bright [ 4 ] = { 4.0, 2.0, 0.0, 1.0 };
	double back [ 4 ] = { };

	workshop::picking_from_rgba ( bright, state );
	workshop::picking_to_rgba ( state, back );
	report.expect ( stock::abs ( state.intensity - 2.0f ) < 0.0001f && state.value == 1.0f && stock::abs ( state.hue - 1.0f / 12.0f ) < 0.0001f && back [ 0 ] == 4.0 && back [ 1 ] == 2.0 && back [ 2 ] == 0.0 && back [ 3 ] == 1.0, "a color brighter than white reads as orange two stops up, and back the same" );

	double plain [ 4 ] = { 0.5, 0.25, 0.0, 0.5 };

	workshop::picking_from_rgba ( plain, state );
	report.expect ( state.intensity == 0.0f && state.value == 0.5f && state.alpha == 0.5f, "while one no brighter than white has no stops" );

}

const gui::node* tests::picking_part ( const workshop::shell& made, float width, int32_t skip ) {

	for ( const gui::node& one : made.ui.nodes ) {

		if ( one.kind != gui::node_kind::VIEWPORT || one.width != width || one.height != PICKER_SQUARE )
			continue;

		if ( skip-- == 0 )
			return &one;

	}

	return nullptr;

}

const gui::node* tests::picking_hex_field ( const workshop::shell& made ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == gui::node_kind::FIELD && one.words.starts ( "#" ) )
			return &one;

	return nullptr;

}

void tests::picking_drag ( workshop::shell& made, const gui::node* part, float across, float down ) {

	gui::node at = *part;
	float x = at.x + at.width * across;
	float y = at.y + at.height * down;

	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, true );
	shell_frame_point ( made, x, y, true );
	shell_frame_point ( made, x, y, false );
	shell_frame_point ( made, x, y, false );

}

void tests::picking_opens_under_a_color_and_sets_it ( check& report ) {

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

	workshop::journal_add ( bench.doc, one, "shape_2d" );
	workshop::journal_set ( bench.doc, one, "shape_2d.color", "1 0 0 1" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	if ( !report.expect ( shell_node ( made, gui::node_kind::SWATCH, nullptr ) && !picking_part ( made, PICKER_SQUARE, 0 ), "a color shows its swatch, with the picker closed" ) )
		return;

	shell_click ( made, gui::node_kind::SWATCH, nullptr );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* square = picking_part ( made, PICKER_SQUARE, 0 );
	const gui::node* hue = picking_part ( made, PICKER_STRIP, 0 );
	const gui::node* alpha = picking_part ( made, PICKER_STRIP, 1 );
	const gui::node* hex = picking_hex_field ( made );

	if ( !report.expect ( square && hue && alpha && hex && hex->words == "#ff0000ff" && hue->x > square->x && alpha->x > hue->x && square->y + square->height <= 720.0f, "a click on the swatch opens a square, a hue strip, an alpha strip and the hex under the field" ) )
		return;

	int32_t steps = bench.doc.steps.count ( );

	picking_drag ( made, hue, 0.5f, 0.5f );
	report.expect ( journal_text ( bench ).find ( "shape_2d.color 0.0 1.0 1.0 1.0" ) >= 0 && bench.doc.steps.count ( ) == steps + 1 && bench.doc.steps.back ( ).title == "Set field" && !made.scrubbing, journal_text ( bench ).get ( ) );

	square = picking_part ( made, PICKER_SQUARE, 0 );
	picking_drag ( made, square, 0.5f, 0.5f );
	report.expect ( journal_text ( bench ).find ( "shape_2d.color 0.25 0.5 0.5 1.0" ) >= 0 && bench.doc.steps.count ( ) == steps + 2, "the square sets shade across and value down, keeping the hue" );

	alpha = picking_part ( made, PICKER_STRIP, 1 );
	picking_drag ( made, alpha, 0.5f, 0.75f );
	report.expect ( journal_text ( bench ).find ( "shape_2d.color 0.25 0.5 0.5 0.25" ) >= 0 && bench.doc.steps.count ( ) == steps + 3, "and the alpha strip how much shows through" );

	workshop::shell_act ( made, "edit_undo" );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( journal_text ( bench ).find ( "shape_2d.color 0.25 0.5 0.5 1.0" ) >= 0, "each drag is one step that undo takes back" );

	gui::node field = *picking_hex_field ( made );

	shell_frame_at ( made, &field, false );
	shell_frame_at ( made, &field, true );
	shell_frame_at ( made, &field, false );

	for ( int32_t i = 0; i < 9; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &field, false );

	}

	made.ui.keys.typed = stock::text ( "#336699" );
	shell_frame_at ( made, &field, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &field, false );
	report.expect ( journal_text ( bench ).find ( "shape_2d.color 0.2 0.4 0.6 1.0" ) >= 0 && bench.doc.steps.count ( ) == steps + 3, journal_text ( bench ).get ( ) );

	shell_frame_point ( made, 0.0f, 0.0f, false );
	field = *picking_hex_field ( made );
	shell_frame_at ( made, &field, false );
	shell_frame_at ( made, &field, true );
	shell_frame_at ( made, &field, false );
	made.ui.keys.backspace = true;
	shell_frame_at ( made, &field, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &field, false );
	report.expect ( made.status_wrong && made.status.find ( "#RRGGBB" ) >= 0 && journal_text ( bench ).find ( "shape_2d.color 0.2 0.4 0.6 1.0" ) >= 0, "a hex that is not a color is refused and says how one is written" );

	shell_frame_point ( made, 0.0f, 0.0f, false );

	const gui::node* stops = shell_field ( made, "0.00" );

	if ( !report.expect ( stops != nullptr, "the intensity shows no stops for a color no brighter than white" ) )
		return;

	gui::node intensity = *stops;

	shell_frame_at ( made, &intensity, false );
	shell_frame_at ( made, &intensity, true );
	shell_frame_at ( made, &intensity, false );

	for ( int32_t i = 0; i < 4; i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &intensity, false );

	}

	made.ui.keys.typed = stock::text ( "1" );
	shell_frame_at ( made, &intensity, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &intensity, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( journal_text ( bench ).find ( "shape_2d.color 0.4 0.8 1.2 1.0" ) >= 0 && picking_hex_field ( made ) && picking_hex_field ( made )->words == "#336699ff" && shell_field ( made, "1.00" ), "one stop of intensity doubles red, green and blue past white, the hex keeping the color under it" );

	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_click ( made, gui::node_kind::SWATCH, nullptr );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( !picking_part ( made, PICKER_SQUARE, 0 ) && !picking_hex_field ( made ), "a second click on the swatch closes it" );

}

void tests::picking_marks_every_color_field ( check& report ) {

	journal_bench bench;
	workshop::action_registry registry;
	workshop::action_context at;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	journal_bench_start ( bench );

	const char* colored [ 11 ] = { "shape_2d", "sprite_2d", "tile_map_2d", "light_2d", "camera_2d", "mesh_3d", "light_3d", "camera_3d", "sky_3d", "sprite_3d", "particles_3d" };
	int32_t colors = 0;
	int32_t others = 0;

	for ( int32_t t = 0; t < 11; t++ ) {

		const world::type_record* type = world::types_at ( bench.game.types, world::types_find ( bench.game.types, colored [ t ] ) );

		for ( int32_t f = 0; type && f < type->fields.count ( ); f++ ) {

			bool four = type->fields [ f ].kind == world::field_kind::RECORD && type->fields [ f ].record == bench.game.types.vector4;

			colors += four && type->fields [ f ].color ? 1 : 0;
			others += four != type->fields [ f ].color ? 1 : 0;

		}

	}

	report.expect ( colors == 14 && others == 0, stock::text ( stock::writer ( ).add ( "every built-in color, and nothing else, is marked a color: " ).number ( colors ).add ( " marked, " ).number ( others ).add ( " wrong" ).get ( ) ).get ( ) );
	report.expect ( world::field_names_color ( "color" ) && world::field_names_color ( "glow_color" ) && !world::field_names_color ( "colors" ) && !world::field_names_color ( "start" ) && !world::field_names_color ( nullptr ), "a game's vector4 is a color when it is named color or ends in _color" );

	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	fonts::pixel_font_open ( bytes, font );

	uint64_t one = workshop::journal_create ( bench.doc );

	workshop::journal_add ( bench.doc, one, "particles_3d" );
	workshop::shell_start ( made, &bench.doc, registry, at, &font, true );
	made.selected = one;
	shell_frame_point ( made, 0.0f, 0.0f, false );
	shell_frame_point ( made, 0.0f, 0.0f, false );

	int32_t swatches = 0;

	for ( const gui::node& node : made.ui.nodes )
		swatches += node.kind == gui::node_kind::SWATCH ? 1 : 0;

	report.expect ( swatches == 2, "particles show a swatch for their start and end colors, each opening the picker" );

	shell_click ( made, gui::node_kind::SWATCH, nullptr );
	shell_frame_point ( made, 0.0f, 0.0f, false );
	report.expect ( picking_part ( made, PICKER_SQUARE, 0 ) && made.picking.key.find ( "particles_3d.start" ) >= 0, made.picking.key.get ( ) );

}

void tests::picking_tests ( suite& into ) {

	into.add ( "picking_turns_shades_into_colors_and_hex", picking_turns_shades_into_colors_and_hex );
	into.add ( "picking_opens_under_a_color_and_sets_it", picking_opens_under_a_color_and_sets_it );
	into.add ( "picking_marks_every_color_field", picking_marks_every_color_field );

}