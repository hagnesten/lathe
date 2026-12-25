#include "tests/dressing_tests/dressing_tests.h"
#include "gui/audit/audit.h"
#include "stock/math/scalar/scalar.h"
#include "world/cells/cells.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "workshop/views/inspector/inspector.h"

void tests::dressing_open ( dressing_bench& bench ) {

	journal_bench_start ( bench.scene );
	workshop::actions_builtin ( bench.registry );
	bench.at.doc = &bench.scene.doc;
	fonts::pixel_font_open ( bench.bytes, bench.font );
	bench.entity = workshop::journal_create ( bench.scene.doc );
	workshop::shell_start ( bench.made, &bench.scene.doc, bench.registry, bench.at, &bench.font, true );
	bench.made.selected = bench.entity;

}

void tests::dressing_frame ( dressing_bench& bench, float width, float height ) {

	gui::pointer_state pointer;

	for ( int32_t i = 0; i < 3; i++ )
		workshop::shell_frame ( bench.made, width, height, pointer );

}

int32_t tests::dressing_row ( const dressing_bench& bench, const char* label ) {

	const stock::list < gui::node >& nodes = bench.made.ui.nodes;

	for ( int32_t i = 0; i < nodes.count ( ); i++ )
		if ( nodes [ i ].kind == gui::node_kind::TEXT && nodes [ i ].words == label && nodes [ i ].want_width > 0.0f )
			return nodes [ i ].parent;

	return NODES_NONE;

}

bool tests::dressing_rows_are_even ( check& report, dressing_bench& bench, const char* label, int32_t rows ) {

	const stock::list < gui::node >& nodes = bench.made.ui.nodes;
	const char* names [ DRESSING_MEASURES ] = { "height", "name column", "value column", "right edge", "line center", "side insets", "gap", "text start" };
	float first [ DRESSING_MEASURES ] = { };
	float worst [ DRESSING_MEASURES ] = { };
	bool seen [ DRESSING_MEASURES ] = { };
	int32_t at = dressing_row ( bench, label );

	if ( !report.expect ( at != NODES_NONE, "the inspector shows the row that is measured" ) )
		return false;

	const gui::node& body = nodes [ nodes [ at ].parent ];
	int32_t counted = 0;
	float below = 0.0f;

	for ( at = body.first; at != NODES_NONE; at = nodes [ at ].next ) {

		const gui::node& row = nodes [ at ];
		const gui::node& name = nodes [ row.first ];
		const gui::node& value = nodes [ name.next ];
		const gui::node& last = nodes [ row.last ];
		const gui::node& box = value.first != NODES_NONE && value.first == value.last ? nodes [ value.first ] : value;
		bool worded = &value == &last && ( box.kind == gui::node_kind::FIELD || box.kind == gui::node_kind::CHOICE );
		float found [ DRESSING_MEASURES ] = { row.height, name.x, value.x, last.x + last.width, name.y + name.height * 0.5f - value.y - value.height * 0.5f, row.x * 2.0f + row.width - body.x * 2.0f - body.width, row.y - below, box.x + box.padding + box.inset };

		for ( int32_t m = 0; m < DRESSING_MEASURES; m++ ) {

			if ( ( m == 6 && counted == 0 ) || ( m == 7 && !worded ) )
				continue;

			if ( !seen [ m ] )
				first [ m ] = m == 4 || m == 5 ? 0.0f : found [ m ];

			seen [ m ] = true;
			worst [ m ] = stock::max ( worst [ m ], stock::abs ( found [ m ] - first [ m ] ) );

		}

		below = row.y + row.height;
		counted++;

	}

	bool even = report.same ( counted, rows, "the component has the rows its first field asks for" );

	for ( int32_t m = 0; m < DRESSING_MEASURES; m++ ) {

		stock::writer said;

		said.add ( "every row's " ).add ( names [ m ] ).add ( " agrees within half a pixel; the worst is off by " ).fixed ( static_cast < double > ( worst [ m ] ), 2 );
		even = report.expect ( seen [ m ] && worst [ m ] <= 0.5f, said.get ( ) ) && even;

	}

	stock::list < gui::audit_note > notes;

	gui::audit_run ( bench.made.ui, notes );

	stock::writer noted;

	noted.add ( "nothing is cut, overlapping or squashed" );

	if ( !notes.empty ( ) ) {

		noted.add ( ": " );
		gui::audit_write ( bench.made.ui, notes [ 0 ], noted );

	}

	return report.expect ( notes.empty ( ), noted.get ( ) ) && even;

}

void tests::dressing_lights_show_only_their_fields ( check& report ) {

	dressing_bench bench;
	const char* kinds [ 4 ] = { "0", "1", "2", "3" };
	const int32_t rows [ 4 ] = { 18, 12, 14, 13 };

	dressing_open ( bench );

	for ( int32_t k = 0; k < 4; k++ ) {

		workshop::journal_set ( bench.scene.doc, bench.entity, "light_3d.kind", kinds [ k ] );

		for ( int32_t w = 0; w < 2; w++ ) {

			dressing_frame ( bench, w == 0 ? 1920.0f : 1100.0f, w == 0 ? 1080.0f : 700.0f );

			if ( !dressing_rows_are_even ( report, bench, "Intensity", rows [ k ] ) )
				return;

		}

		report.expect ( ( dressing_row ( bench, "Shadow Reach" ) != NODES_NONE ) == ( k == 0 ), "the shadow rings show for a sun and not for the lamps" );
		report.expect ( ( dressing_row ( bench, "Traced" ) != NODES_NONE ) == ( k == 0 ), "traced shadows show for a sun alone" );
		report.expect ( ( dressing_row ( bench, "Cone" ) != NODES_NONE ) == ( k == 2 ), "a cone shows for a spot light alone" );
		report.expect ( ( dressing_row ( bench, "Size" ) != NODES_NONE ) == ( k == 0 || k == 3 ), "a size shows for the picture of a sun and for an area light" );
		report.expect ( ( dressing_row ( bench, "Shape" ) != NODES_NONE ) == ( k == 3 ) && ( dressing_row ( bench, "Wide" ) != NODES_NONE ) == ( k != 3 ), "an area light has a shape and the others a width" );
		report.expect ( dressing_row ( bench, "Shade" ) != NODES_NONE, "and every light takes a picture" );

	}

}

void tests::dressing_camera_effects_line_up ( check& report ) {

	dressing_bench bench;
	const char* fields [ 3 ] = { "exposure_3d.automatic", "exposure_3d.automatic", "grading_3d.temperature" };
	const char* values [ 3 ] = { "true", "false", "5000" };
	const char* labels [ 3 ] = { "Highlights", "Highlights", "Temperature" };
	const int32_t rows [ 3 ] = { 12, 3, 13 };

	dressing_open ( bench );

	for ( int32_t k = 0; k < 3; k++ ) {

		if ( !report.expect ( workshop::journal_set ( bench.scene.doc, bench.entity, fields [ k ], values [ k ] ), "the camera gets the effect" ) )
			return;

		for ( int32_t w = 0; w < 2; w++ ) {

			dressing_frame ( bench, w == 0 ? 1920.0f : 1100.0f, w == 0 ? 1080.0f : 700.0f );

			if ( !dressing_rows_are_even ( report, bench, labels [ k ], rows [ k ] ) )
				return;

		}

	}

}

void tests::dressing_numbers_stand_in_columns ( check& report ) {

	dressing_bench bench;
	const char* labels [ 3 ] = { "Red", "Gamma", "Gain" };
	float left [ 3 ] = { };
	float worst = 0.0f;

	dressing_open ( bench );
	workshop::journal_set ( bench.scene.doc, bench.entity, "grading_3d.gain", "1.0625 0.5 12.375" );
	workshop::journal_set ( bench.scene.doc, bench.entity, "grading_3d.gamma", "1 1.25 1" );
	dressing_frame ( bench, 1920.0f, 1080.0f );

	for ( int32_t r = 0; r < 3; r++ ) {

		const stock::list < gui::node >& nodes = bench.made.ui.nodes;
		int32_t row = dressing_row ( bench, labels [ r ] );

		if ( !report.expect ( row != NODES_NONE, "the inspector shows the row" ) )
			return;

		int32_t pair = nodes [ nodes [ row ].first ].next;

		for ( int32_t i = 0; i < 3 && report.expect ( pair != NODES_NONE, "with its three numbers" ); i++ ) {

			if ( r == 0 )
				left [ i ] = nodes [ pair ].x;

			worst = stock::max ( worst, stock::abs ( nodes [ pair ].x - left [ i ] ) );
			pair = nodes [ pair ].next;

		}

	}

	stock::writer said;

	said.add ( "x, y and z stand under each other whatever the numbers are, within " ).fixed ( static_cast < double > ( worst ), 2 ).add ( " of a pixel" );
	report.expect ( worst <= 0.5f, said.get ( ) );

}

void tests::dressing_press ( dressing_bench& bench, const char* label ) {

	gui::pointer_state pointer;
	int32_t row = dressing_row ( bench, label );

	if ( row == NODES_NONE )
		return;

	const gui::node& box = bench.made.ui.nodes [ bench.made.ui.nodes [ bench.made.ui.nodes [ row ].first ].next ];

	pointer.inside = true;
	pointer.x = box.x + box.width * 0.5f;
	pointer.y = box.y + box.height * 0.5f;

	for ( int32_t i = 0; i < 3; i++ ) {

		pointer.down = i == 1;
		workshop::shell_frame ( bench.made, 1920.0f, 1080.0f, pointer );

	}

	dressing_frame ( bench, 1920.0f, 1080.0f );

}

bool tests::dressing_reads ( const dressing_bench& bench, const char* words ) {

	for ( const gui::node& one : bench.made.ui.nodes )
		if ( one.kind == gui::node_kind::FIELD && one.words == words )
			return true;

	return false;

}

void tests::dressing_long_numbers_are_shown_short ( check& report ) {

	dressing_bench bench;

	dressing_open ( bench );
	workshop::journal_set ( bench.scene.doc, bench.entity, "grading_3d.gain", "0.1234567 0.5 12.375" );
	dressing_frame ( bench, 1920.0f, 1080.0f );
	report.expect ( dressing_reads ( bench, "0.123457" ) && !dressing_reads ( bench, "0.1234567" ), "a long number is shown with six decimals" );
	report.expect ( dressing_reads ( bench, "12.375" ), "a short one as it is" );
	dressing_press ( bench, "Gain" );
	report.expect ( bench.made.ui.editing == "0.1234567", bench.made.ui.editing.get ( ) );
	bench.made.ui.keys.enter = true;
	dressing_frame ( bench, 1920.0f, 1080.0f );
	bench.made.ui.keys.enter = false;
	dressing_frame ( bench, 1920.0f, 1080.0f );
	report.expect ( dressing_grading ( bench ).gain.x == 0.1234567f, "editing it starts from the whole number and Enter keeps it" );
	report.expect ( workshop::views_inspector_short ( stock::text ( "1.0000000000000013" ), 1.0000000000000013 ) == "1.0", "the noise at the end of a time is left out" );
	report.expect ( workshop::views_inspector_short ( stock::text ( "0.00012345" ), 0.00012345 ) == "0.00012345", "a very small number is shown whole" );

}

void tests::dressing_layers_have_boxes ( check& report ) {

	dressing_bench bench;
	const char* pressed [ 5 ] = { "Layers", "Layer 1", "All", "All", "Actors" };
	const uint32_t masks [ 5 ] = { 2, 3, 65535, 0, 2 };

	dressing_open ( bench );
	workshop::journal_set ( bench.scene.doc, bench.entity, "lit_3d.layers", "2" );
	report.expect ( workshop::journal_set ( bench.scene.doc, workshop::journal_create ( bench.scene.doc ), "light_layers.layer_2", "\"Actors\"" ), "the second layer gets a name" );
	dressing_frame ( bench, 1920.0f, 1080.0f );

	int32_t row = dressing_row ( bench, "Layers" );

	if ( !report.expect ( row != NODES_NONE && dressing_row ( bench, "Layer 1" ) == NODES_NONE, "the inspector shows the layers in one row" ) )
		return;

	report.expect ( bench.made.ui.nodes [ bench.made.ui.nodes [ bench.made.ui.nodes [ row ].first ].next ].words == "Actors", "with the name of the one that is ticked" );

	for ( int32_t i = 0; i < 5; i++ ) {

		if ( !report.expect ( dressing_row ( bench, pressed [ i ] ) != NODES_NONE, stock::writer ( ).add ( "there is a row called " ).add ( pressed [ i ] ).get ( ) ) )
			return;

		dressing_press ( bench, pressed [ i ] );

		const lathe::lit_3d* now = reinterpret_cast < const lathe::lit_3d* > ( world::world_read ( bench.scene.game, workshop::journal_entity ( bench.scene.doc, bench.entity ), bench.scene.game.types.lit_3d ) );

		if ( !report.expect ( now && now->layers == masks [ i ], stock::writer ( ).add ( "after a press on " ).add ( pressed [ i ] ).add ( " the mask is " ).number ( now ? now->layers : 0u ).add ( "; the last action was " ).add ( bench.made.log.empty ( ) ? stock::text ( "none" ) : bench.made.log.back ( ) ).get ( ) ) )
			return;

	}

	for ( int32_t w = 0; w < 2; w++ ) {

		dressing_frame ( bench, w == 0 ? 1920.0f : 1100.0f, w == 0 ? 1080.0f : 700.0f );
		dressing_rows_are_even ( report, bench, "Actors", 18 );

	}

}

lathe::grading_3d tests::dressing_grading ( const dressing_bench& bench ) {

	lathe::grading_3d now;

	world::cells_read ( bench.scene.game, workshop::journal_entity ( bench.scene.doc, bench.entity ), bench.scene.game.types.grading_3d, now );

	return now;

}

void tests::dressing_dropper_picks_white ( check& report ) {

	dressing_bench bench;
	gui::pointer_state pointer;
	int32_t tool = NODES_NONE;

	dressing_open ( bench );
	workshop::journal_set ( bench.scene.doc, bench.entity, "grading_3d.tint", "0.2" );
	dressing_frame ( bench, 1920.0f, 1080.0f );

	const stock::list < gui::node >& nodes = bench.made.ui.nodes;

	for ( int32_t i = 0; i < nodes.count ( ); i++ )
		if ( nodes [ i ].shape == gui::glyph::DROPPER )
			tool = i;

	if ( !report.expect ( tool != NODES_NONE, "a grading's header has a dropper" ) )
		return;

	const gui::node& head = nodes [ nodes [ tool ].parent ];
	const gui::node& bin = nodes [ nodes [ tool ].next ];

	report.expect ( stock::abs ( nodes [ tool ].y + nodes [ tool ].height * 0.5f - head.y - head.height * 0.5f ) <= 0.5f && nodes [ tool ].width == bin.width && nodes [ tool ].height == bin.height, "centered in the header, as large as the button beside it" );
	pointer.inside = true;
	pointer.x = nodes [ tool ].x + nodes [ tool ].width * 0.5f;
	pointer.y = nodes [ tool ].y + nodes [ tool ].height * 0.5f;

	for ( int32_t i = 0; i < 3; i++ ) {

		pointer.down = i == 1;
		workshop::shell_frame ( bench.made, 1920.0f, 1080.0f, pointer );

	}

	if ( !report.expect ( bench.made.whitening.id == bench.entity, "a press on it starts picking" ) )
		return;

	const float lamp [ 3 ] = { 1.84512f, 0.82606f, 0.23325f };

	stock::bytes_copy ( bench.made.whitening.light, lamp, sizeof ( lamp ) );
	bench.made.whitening.found = true;
	dressing_frame ( bench, 1920.0f, 1080.0f );

	lathe::grading_3d now = dressing_grading ( bench );

	report.expect ( stock::abs ( now.temperature - 2856.0f ) < 60.0f && stock::abs ( now.tint + 0.106f ) < 0.02f && bench.made.whitening.id == 0, stock::writer ( ).add ( "lamplight that was picked sets the white to the lamp's: " ).fixed ( now.temperature, 0 ).add ( " K" ).get ( ) );

}

void tests::dressing_pull ( dressing_bench& bench, float x, float y, float to_x, float to_y, bool twice ) {

	gui::pointer_state pointer;

	pointer.inside = true;

	for ( int32_t i = 0; i < 4; i++ ) {

		pointer.down = i == 1 || i == 2;
		pointer.twice = twice && i == 1;
		pointer.x = i < 2 ? x : to_x;
		pointer.y = i < 2 ? y : to_y;
		workshop::shell_frame ( bench.made, 1920.0f, 1080.0f, pointer );

	}

	dressing_frame ( bench, 1920.0f, 1080.0f );

}

int32_t tests::dressing_wheels_row ( const dressing_bench& bench ) {

	const stock::list < gui::node >& nodes = bench.made.ui.nodes;

	for ( int32_t i = 0; i < nodes.count ( ); i++ )
		if ( nodes [ i ].kind == gui::node_kind::TEXT && nodes [ i ].words == "Gain" && nodes [ i ].next != NODES_NONE && nodes [ nodes [ i ].next ].kind == gui::node_kind::VIEWPORT )
			return nodes [ nodes [ i ].parent ].parent;

	return NODES_NONE;

}

void tests::dressing_wheels_line_up ( check& report, dressing_bench& bench ) {

	const stock::list < gui::node >& nodes = bench.made.ui.nodes;
	int32_t row = dressing_wheels_row ( bench );

	if ( !report.expect ( row != NODES_NONE, "three wheels stand under the header" ) )
		return;

	const gui::node& box = nodes [ row ];
	float left [ 3 ] = { };
	float side = 0.0f;
	float worst = 0.0f;
	int32_t column = box.first;

	for ( int32_t i = 0; i < 3; i++ ) {

		const gui::node& name = nodes [ nodes [ column ].first ];
		const gui::node& disc = nodes [ name.next ];
		const gui::node& bar = nodes [ disc.next ];

		left [ i ] = disc.x;
		side = i == 0 ? disc.width : side;
		worst = stock::max ( worst, stock::max ( stock::abs ( disc.width - side ), stock::abs ( disc.height - side ) ) );
		worst = stock::max ( worst, stock::max ( stock::abs ( bar.x - disc.x ), stock::abs ( bar.width - disc.width ) ) );
		worst = stock::max ( worst, stock::abs ( name.x + name.width * 0.5f - disc.x - disc.width * 0.5f ) );
		column = nodes [ column ].next;

	}

	worst = stock::max ( worst, stock::abs ( left [ 2 ] - left [ 1 ] - left [ 1 ] + left [ 0 ] ) );
	worst = stock::max ( worst, stock::abs ( left [ 0 ] - box.x - ( box.x + box.width - left [ 2 ] - side ) ) );
	report.expect ( worst <= 0.5f && side >= 48.0f, stock::writer ( ).add ( "they are equally large, evenly spaced and centered under their names, off by " ).fixed ( static_cast < double > ( worst ), 2 ).add ( " of a pixel at a width of " ).fixed ( static_cast < double > ( side ), 0 ).get ( ) );

	stock::list < gui::audit_note > notes;

	gui::audit_run ( bench.made.ui, notes );
	report.expect ( notes.empty ( ), "and nothing is cut, overlapping or squashed" );

}

void tests::dressing_wheels_color_the_picture ( check& report ) {

	dressing_bench bench;
	int32_t tool = NODES_NONE;

	dressing_open ( bench );
	workshop::journal_set ( bench.scene.doc, bench.entity, "grading_3d.tint", "0.2" );
	dressing_frame ( bench, 1920.0f, 1080.0f );

	const stock::list < gui::node >& nodes = bench.made.ui.nodes;

	for ( int32_t i = 0; i < nodes.count ( ); i++ )
		if ( nodes [ i ].shape == gui::glyph::WHEELS )
			tool = i;

	if ( !report.expect ( tool != NODES_NONE && dressing_wheels_row ( bench ) == NODES_NONE, "a grading's header has a button for its wheels, which are closed" ) )
		return;

	float x = nodes [ tool ].x + nodes [ tool ].width * 0.5f;
	float y = nodes [ tool ].y + nodes [ tool ].height * 0.5f;

	dressing_pull ( bench, x, y, x, y, false );
	dressing_wheels_line_up ( report, bench );
	dressing_frame ( bench, 1100.0f, 700.0f );
	dressing_wheels_line_up ( report, bench );
	dressing_frame ( bench, 1920.0f, 1080.0f );

	int32_t row = dressing_wheels_row ( bench );

	if ( row == NODES_NONE )
		return;

	const gui::node disc = nodes [ nodes [ nodes [ nodes [ row ].last ].first ].next ];
	const gui::node bar = nodes [ nodes [ nodes [ nodes [ nodes [ row ].first ].first ].next ].next ];
	lathe::grading_3d now;

	x = disc.x + disc.width * 0.5f;
	y = disc.y + disc.height * 0.5f;
	dressing_pull ( bench, x, y, disc.x + disc.width - 1.0f, y, false );
	now = dressing_grading ( bench );
	report.expect ( stock::abs ( now.gain.x - 1.5f ) < 0.001f && stock::abs ( now.gain.y - 0.75f ) < 0.001f && stock::abs ( now.gain.z - 0.75f ) < 0.001f, "a gain pulled all the way to red is 1.5 0.75 0.75, as bright on average as before" );
	workshop::journal_undo ( bench.scene.doc );
	now = dressing_grading ( bench );
	report.expect ( now.gain.x == 1.0f && now.gain.y == 1.0f, "one undo takes the whole pull back" );
	workshop::journal_redo ( bench.scene.doc );
	dressing_frame ( bench, 1920.0f, 1080.0f );
	dressing_pull ( bench, x, y, x, y, true );
	now = dressing_grading ( bench );
	report.expect ( stock::abs ( now.gain.x - 1.0f ) < 0.001f && stock::abs ( now.gain.z - 1.0f ) < 0.001f, "a double press takes its color out" );
	y = bar.y + bar.height * 0.5f;
	dressing_pull ( bench, bar.x + bar.width * 0.5f, y, bar.x + 4.0f + ( bar.width - 8.0f ) * 0.75f, y, false );
	now = dressing_grading ( bench );
	report.expect ( stock::abs ( now.lift.x - 0.5f ) < 0.001f && stock::abs ( now.lift.y - 0.5f ) < 0.001f && stock::abs ( now.lift.z - 0.5f ) < 0.001f, "the bar under lift moves red, green and blue together" );

}

void tests::dressing_tests ( suite& into ) {
	into.add ( "dressing_lights_show_only_their_fields", dressing_lights_show_only_their_fields );
	into.add ( "dressing_camera_effects_line_up", dressing_camera_effects_line_up );
	into.add ( "dressing_numbers_stand_in_columns", dressing_numbers_stand_in_columns );
	into.add ( "dressing_long_numbers_are_shown_short", dressing_long_numbers_are_shown_short );
	into.add ( "dressing_layers_have_boxes", dressing_layers_have_boxes );
	into.add ( "dressing_dropper_picks_white", dressing_dropper_picks_white );
	into.add ( "dressing_wheels_color_the_picture", dressing_wheels_color_the_picture );

}