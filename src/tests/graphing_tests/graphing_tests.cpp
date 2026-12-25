#include "tests/graphing_tests/graphing_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/surfacing_tests/surfacing_tests.h"
#include "workshop/views/graph/graph.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool tests::graphing_bench ( check& report, mixing_bench& made ) {

	if ( !mixing_bench_open ( report, made, nullptr ) )
		return false;

	build_write ( made.root, "moss.wires", GRAPHING_TEST_GRAPH );
	build_write ( made.root, "half.wires", "lathe wires 1\n@1 input 0.0 0.0\n@1 name \"what\"\n@1 value 1.0\n@2 times 200.0 0.0\n@2 a from @1\n@2 b 0.5\n@3 output 400.0 0.0\n@3 name \"half\"\n@3 value from @2\n" );
	made.made.graphing.path = stock::text ( "moss.wires" );

	return true;

}

stock::text tests::graphing_file ( const mixing_bench& made ) {

	return surfacing_file ( made, "moss.wires" );

}

void tests::graphing_show ( mixing_bench& made, float width, float height ) {

	gui::pointer_state away;

	workshop::shell_show ( made.made, workshop::dock_view::GRAPH );

	for ( int32_t i = 0; i < 3; i++ )
		workshop::shell_frame ( made.made, width, height, away );

}

const gui::node* tests::graphing_row ( const mixing_bench& made, const char* words ) {

	const gui::context& ui = made.made.ui;

	for ( const gui::node& one : ui.nodes )
		if ( one.kind == gui::node_kind::TEXT && one.words == words && one.want_width == GRAPH_NAME )
			return &ui.nodes [ one.parent ];

	return nullptr;

}

void tests::graphing_dot ( const mixing_bench& made, uint64_t node, bool output, const char* name, float& x, float& y ) {

	const workshop::graphing_sheet& sheet = made.made.graphing;
	const workshop::graphing_ports* ports = workshop::views_graph_ports ( sheet, node );
	int32_t at = workshop::views_graph_socket ( output ? ports->outputs : ports->inputs, stock::text ( name ) );

	workshop::views_graph_dot ( workshop::views_graph_place ( made.made, *models::wires_find ( sheet.graph, node ) ), output, at, x, y );
	x = sheet.box [ 0 ] + GRAPH_MARGIN + sheet.pan [ 0 ] + x * sheet.zoom;
	y = sheet.box [ 1 ] + GRAPH_MARGIN + sheet.pan [ 1 ] + y * sheet.zoom;

}

void tests::graphing_drag ( mixing_bench& made, float x0, float y0, float x1, float y1 ) {

	mixing_pointer ( made, x0, y0, false );
	mixing_pointer ( made, x0, y0, true );
	mixing_pointer ( made, ( x0 + x1 ) * 0.5f, ( y0 + y1 ) * 0.5f, true );
	mixing_pointer ( made, x1, y1, true );
	mixing_pointer ( made, x1, y1, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );

}

void tests::graphing_actions_edit_the_file_and_undo ( check& report ) {

	mixing_bench made;
	const char* lines [ 9 ] [ 2 ] = {
		{ "graph_add path=moss.wires kind=mix x=200 y=40", "@4 mix 200.0 40.0\n" },
		{ "graph_link path=moss.wires from=2 to=4 input=a", "@4 a from @2\n" },
		{ "graph_link path=moss.wires from=4 output=mixed to=1 input=color", "@1 color from @4\n" },
		{ "graph_set path=moss.wires node=4 part=share value=0.25", "@4 share 0.25\n" },
		{ "graph_set path=moss.wires node=4 part=b value=\"1 0.5 0\"", "@4 b 1.0 0.5 0.0\n" },
		{ "graph_set path=moss.wires node=3 part=name value=wet", "@3 name \"wet\"\n" },
		{ "graph_move path=moss.wires node=2 x=-40 y=16", "@2 color -40.0 16.0\n" },
		{ "graph_add path=moss.wires kind=part", "@5 part 0.0 0.0\n" },
		{ "graph_set path=moss.wires node=5 part=file value=half.wires", "@5 file \"half.wires\"\n" }
	};

	if ( !graphing_bench ( report, made ) )
		return;

	for ( const auto& line : lines ) {

		workshop::shell_act ( made.made, line [ 0 ] );
		report.expect ( !made.made.status_wrong && graphing_file ( made ).find ( line [ 1 ] ) >= 0, stock::writer ( ).add ( line [ 0 ] ).add ( ": " ).add ( made.made.status ).take ( ).get ( ) );

	}

	workshop::shell_act ( made.made, "graph_link path=moss.wires from=3 to=5 input=what" );
	workshop::shell_act ( made.made, "graph_link path=moss.wires from=5 output=half to=1 input=rough" );
	report.expect ( graphing_file ( made ).find ( "@5 what from @3\n" ) >= 0 && graphing_file ( made ).find ( "@1 rough from @5\n" ) >= 0, "a part is connected by the names its own graph gives" );
	workshop::shell_act ( made.made, "graph_remove path=moss.wires node=4" );
	report.expect ( graphing_file ( made ).find ( "@4" ) < 0 && graphing_file ( made ).find ( "@1 color" ) < 0, "a node that goes takes its wires with it" );
	report.same ( made.bench.doc.at, 12, "each is one step" );

	for ( int32_t i = 0; i < 12; i++ )
		workshop::shell_act ( made.made, "edit_undo" );

	report.expect ( graphing_file ( made ) == GRAPHING_TEST_GRAPH, "and undone, the file is as it was" );
	workshop::shell_act ( made.made, "graph_add path=moss.wires kind=formula" );
	workshop::shell_act ( made.made, "graph_set path=moss.wires node=4 part=formula value=\"a * b\"" );
	workshop::shell_act ( made.made, "graph_link path=moss.wires from=3 to=4 input=a" );
	workshop::shell_act ( made.made, "graph_set path=moss.wires node=4 part=b value=0.5" );
	report.expect ( graphing_file ( made ).find ( "@4 a from @3\n@4 b 0.5\n" ) >= 0, "a formula's names are its inputs" );
	workshop::shell_act ( made.made, "graph_set path=moss.wires node=4 part=formula value=\"b + c\"" );
	report.expect ( graphing_file ( made ).find ( "@4 a" ) < 0 && graphing_file ( made ).find ( "@4 b 0.5\n" ) >= 0, "a name that leaves the formula takes its wire along, and one that stays keeps its value" );
	workshop::shell_act ( made.made, "graph_new path=art/bark.wires" );
	report.expect ( made.made.graphing.path == "art/bark.wires" && surfacing_file ( made, "art/bark.wires" ).starts ( "lathe wires 1\n@1 surface" ), "a new graph is made in a new folder, and shown" );
	workshop::shell_act ( made.made, "graph_new path=art/dusk.wires for=filter" );
	workshop::graphing_look ( made.made.graphing, made.made.at->game );
	report.expect ( surfacing_file ( made, "art/dusk.wires" ).starts ( "lathe wires 1\n@1 filter" ) && made.made.graphing.use == models::wire_use::FILTER && made.made.graphing.paint.problem.empty ( ) && made.made.graphing.cost > 0, "and one for a filter works as it is" );
	workshop::shell_act ( made.made, "graph_new path=art/mist.wires for=live" );
	workshop::graphing_look ( made.made.graphing, made.made.at->game );
	report.expect ( surfacing_file ( made, "art/mist.wires" ).starts ( "lathe wires 1\n@1 live" ) && made.made.graphing.use == models::wire_use::LIVE && made.made.graphing.cost > 0, made.made.graphing.paint.problem.empty ( ) ? "and one for a live picture" : made.made.graphing.paint.problem.get ( ) );
	mixing_bench_close ( made );

}

void tests::graphing_actions_refuse_what_would_break_it ( check& report ) {

	mixing_bench made;
	const char* lines [ 12 ] [ 2 ] = {
		{ "graph_link path=moss.wires from=1 to=2 input=color", "Surface gives no output" },
		{ "graph_link path=moss.wires from=2 output=red to=1 input=rough", "Color gives no red" },
		{ "graph_link path=moss.wires from=2 to=1 input=wet", "Surface has no wet" },
		{ "graph_link path=moss.wires from=9 to=1 input=color", "moss.wires has no node 9" },
		{ "graph_remove path=moss.wires node=1", "a graph keeps its surface node" },
		{ "graph_add path=moss.wires kind=surface", "moss.wires already has its surface node" },
		{ "graph_set path=moss.wires node=3 part=value value=much", "value cannot be much" },
		{ "graph_set path=moss.wires node=3 part=name value=\"Very wet\"", "name cannot be Very wet; a name is lowercase letters, digits and underscores" },
		{ "graph_set path=moss.wires node=3 part=picture value=a.png", "Number has no picture" },
		{ "graph_set path=moss.wires node=3 part=formula value=a", "Number has no formula" },
		{ "graph_new path=moss.wires", "there is already a moss.wires" },
		{ "graph_open path=moss.shade", "a graph's path ends in .wires" }
	};

	if ( !graphing_bench ( report, made ) )
		return;

	for ( const auto& line : lines ) {

		workshop::shell_act ( made.made, line [ 0 ] );
		report.expect ( made.made.status_wrong && made.made.status == line [ 1 ], stock::writer ( ).add ( line [ 0 ] ).add ( ": " ).add ( made.made.status ).take ( ).get ( ) );

	}

	report.same ( made.bench.doc.at, 0, "and nothing refused is a step" );
	workshop::shell_act ( made.made, "graph_add path=moss.wires kind=add" );
	workshop::shell_act ( made.made, "graph_add path=moss.wires kind=add" );
	workshop::shell_act ( made.made, "graph_link path=moss.wires from=4 to=5 input=a" );
	workshop::shell_act ( made.made, "graph_link path=moss.wires from=5 to=4 input=a" );
	report.expect ( made.made.status_wrong && made.made.status == "that wire would go round in a circle", made.made.status.get ( ) );
	mixing_bench_close ( made );

}

void tests::graphing_view_drags_wires_and_nodes ( check& report ) {

	mixing_bench made;
	float x0 = 0.0f;
	float y0 = 0.0f;
	float x1 = 0.0f;
	float y1 = 0.0f;

	if ( !graphing_bench ( report, made ) )
		return;

	graphing_show ( made, 1920.0f, 1080.0f );

	const workshop::graphing_sheet& sheet = made.made.graphing;

	if ( !report.expect ( sheet.graph.nodes.count ( ) == 3 && sheet.paint.problem.empty ( ) && sheet.cost > 0, sheet.paint.problem.empty ( ) ? "the graph is read and compiled, and its cost counted" : sheet.paint.problem.get ( ) ) ) {

		mixing_bench_close ( made );

		return;

	}

	for ( const models::wire_node& node : sheet.graph.nodes ) {

		workshop::graph_place place = workshop::views_graph_place ( made.made, node );
		float left = GRAPH_MARGIN + sheet.pan [ 0 ] + place.left * sheet.zoom;
		float top = GRAPH_MARGIN + sheet.pan [ 1 ] + place.top * sheet.zoom;

		report.expect ( left >= GRAPH_MARGIN - 1.0f && top >= GRAPH_MARGIN - 1.0f && left + GRAPH_NODE_WIDTH * sheet.zoom <= sheet.box [ 2 ] - GRAPH_MARGIN + 1.0f && top + place.height * sheet.zoom <= sheet.box [ 3 ] - GRAPH_MARGIN + 1.0f, "a graph opens with every node inside the view's margin" );

	}

	graphing_dot ( made, 3, true, "value", x0, y0 );
	graphing_dot ( made, 1, false, "rough", x1, y1 );
	graphing_drag ( made, x0, y0, x1 + 40.0f, y1 );
	report.expect ( graphing_file ( made ).find ( "@1 rough from @3\n" ) >= 0 && made.bench.doc.at == 1, "a wire dragged from an output onto an input's row connects them in one step" );
	graphing_dot ( made, 1, false, "metal", x0, y0 );
	graphing_drag ( made, x1, y1, x0, y0 );
	report.expect ( graphing_file ( made ).find ( "@1 metal from @3\n" ) >= 0, "a wire taken off an input can be put on another" );
	graphing_drag ( made, x1, y1, x1 - 60.0f, y1 + 300.0f );
	report.expect ( graphing_file ( made ).find ( "@1 rough" ) < 0, "and let go over nothing it is gone" );

	models::wire_node before = *models::wires_find ( sheet.graph, 3 );
	int32_t steps = made.bench.doc.at;

	x0 = sheet.box [ 0 ] + GRAPH_MARGIN + sheet.pan [ 0 ] + before.place [ 0 ] + 60.0f;
	y0 = sheet.box [ 1 ] + GRAPH_MARGIN + sheet.pan [ 1 ] + before.place [ 1 ] + 10.0f;
	graphing_drag ( made, x0, y0, x0 + 50.0f, y0 + 81.0f );
	report.expect ( graphing_file ( made ).find ( "@3 number 48.0 200.0\n" ) >= 0 && made.bench.doc.at == steps + 1 && sheet.picked == 3, "a node dragged by its head lands on the eight-pixel grid in one step" );
	x0 = sheet.box [ 0 ] + 20.0f;
	y0 = sheet.box [ 1 ] + sheet.box [ 3 ] - 20.0f;
	x1 = sheet.pan [ 0 ];
	y1 = sheet.pan [ 1 ];
	graphing_drag ( made, x0, y0, x0 + 30.0f, y0 - 40.0f );
	report.expect ( sheet.pan [ 0 ] == x1 + 30.0f && sheet.pan [ 1 ] == y1 - 40.0f && sheet.picked == 0 && made.bench.doc.at == steps + 1, "dragging the ground moves the view and is no step" );
	graphing_dot ( made, 1, false, "color", x0, y0 );

	gui::pointer_state wheel;

	wheel.x = x0;
	wheel.y = y0;
	wheel.inside = true;
	wheel.wheel = 2.0f;
	workshop::shell_frame ( made.made, 1920.0f, 1080.0f, wheel );
	graphing_dot ( made, 1, false, "color", x1, y1 );
	report.expect ( stock::abs ( sheet.zoom - 1.21f ) < 0.001f && stock::abs ( x1 - x0 ) < 0.01f && stock::abs ( y1 - y0 ) < 0.01f, "the wheel zooms about the pointer" );
	mixing_bench_close ( made );

}

void tests::graphing_view_edits_the_picked_node ( check& report ) {

	mixing_bench made;

	if ( !graphing_bench ( report, made ) )
		return;

	made.made.graphing.picked = 3;
	graphing_show ( made, 1920.0f, 1080.0f );
	mixing_click ( made, mixing_within ( made, graphing_row ( made, "Value" ), gui::node_kind::FIELD, nullptr ) );
	mixing_type ( made, "0.75" );
	report.expect ( graphing_file ( made ).find ( "@3 value 0.75\n" ) >= 0, "a number typed in the panel is the node's" );
	mixing_click ( made, mixing_within ( made, graphing_row ( made, "Name" ), gui::node_kind::FIELD, nullptr ) );
	mixing_type ( made, "wet" );
	report.expect ( graphing_file ( made ).find ( "@3 name \"wet\"\n" ) >= 0, "and so is its name" );
	made.made.graphing.picked = 1;
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	report.expect ( mixing_within ( made, graphing_row ( made, "Color" ), gui::node_kind::TEXT, "From Color: moss" ) != nullptr, "an input with a wire says where it comes from" );
	mixing_click ( made, mixing_within ( made, graphing_row ( made, "Rough" ), gui::node_kind::BUTTON, "Set numbers" ) );
	report.expect ( graphing_file ( made ).find ( "@1 rough 1.0\n" ) >= 0, "an input left to the material can be given numbers" );
	mixing_click ( made, mixing_within ( made, graphing_row ( made, "Rough" ), gui::node_kind::BUTTON, "Clear" ) );
	report.expect ( graphing_file ( made ).find ( "@1 rough" ) < 0, "and left to it again" );
	made.made.graphing.sought = stock::text ( "STONES" );
	made.made.graphing.picked = 0;
	mixing_pointer ( made, 0.0f, 0.0f, false );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	report.expect ( shell_node ( made.made, gui::node_kind::SELECTABLE, "Cells" ) && !shell_node ( made.made, gui::node_kind::SELECTABLE, "Multiply" ), "the list finds nodes by what they say they do" );
	mixing_click ( made, shell_node ( made.made, gui::node_kind::SELECTABLE, "Cells" ) );
	report.expect ( graphing_file ( made ).find ( "@4 cells " ) >= 0 && made.made.graphing.picked == 4 && graphing_row ( made, "Size" ), "and a click puts one in the graph and picks it" );
	mixing_bench_close ( made );

}

void tests::graphing_view_measures_up ( check& report ) {

	mixing_bench made;
	const float sizes [ 2 ] [ 2 ] = { { 1920.0f, 1080.0f }, { 1100.0f, 1000.0f } };

	if ( !graphing_bench ( report, made ) )
		return;

	workshop::shell_act ( made.made, "graph_add path=moss.wires kind=numbers x=0 y=200" );
	workshop::shell_act ( made.made, "graph_set path=moss.wires node=4 part=value value=\"0.25 -1.5 0.125 100\"" );

	for ( const auto& size : sizes ) {

		for ( uint64_t node = 1; node <= 4; node++ ) {

			stock::writer said;
			stock::text where = stock::writer ( ).add ( "at " ).number ( static_cast < int64_t > ( size [ 0 ] ) ).add ( ", node " ).natural ( node ).add ( ": " ).take ( );
			const gui::context& ui = made.made.ui;
			float left = -1.0f;
			float right = -1.0f;
			int32_t rows = 0;
			int32_t uneven = 0;
			int32_t off = 0;

			made.made.graphing.picked = node;
			graphing_show ( made, size [ 0 ], size [ 1 ] );

			int32_t notes = shell_audit_notes ( made.made, size [ 0 ], size [ 1 ], said );

			report.expect ( notes == 0, stock::writer ( ).add ( where ).add ( notes == 0 ? "nothing is cut, overlaps or spills" : said.get ( ) ).take ( ).get ( ) );

			for ( const gui::node& name : ui.nodes ) {

				if ( name.kind != gui::node_kind::TEXT || name.want_width != GRAPH_NAME || name.words == "Graph" )
					continue;

				const gui::node& row = ui.nodes [ name.parent ];
				float end = 0.0f;

				for ( int32_t part = row.first; part != NODES_NONE; part = ui.nodes [ part ].next ) {

					const gui::node& each = ui.nodes [ part ];

					off += each.height > 0.0f && stock::abs ( ( each.y + each.height * 0.5f ) - ( row.y + row.height * 0.5f ) ) > 0.5f ? 1 : 0;
					end = each.x + each.width;

				}

				left = rows == 0 ? row.x : left;
				right = rows == 0 ? end : right;
				uneven += row.x != left || end != right || row.height != made.made.look.control_height ? 1 : 0;
				rows++;

			}

			report.expect ( rows >= 2 || node == 3, stock::writer ( ).add ( where ).add ( "its rows are there" ).take ( ).get ( ) );
			report.same ( uneven, 0, stock::writer ( ).add ( where ).add ( "every row starts and ends with the others and is one control tall" ).take ( ).get ( ) );
			report.same ( off, 0, stock::writer ( ).add ( where ).add ( "what is in a row is centered on it" ).take ( ).get ( ) );

		}

	}

	mixing_bench_close ( made );

}

void tests::graphing_tests ( suite& into ) {

	into.add ( "graphing_actions_edit_the_file_and_undo", graphing_actions_edit_the_file_and_undo );
	into.add ( "graphing_actions_refuse_what_would_break_it", graphing_actions_refuse_what_would_break_it );
	into.add ( "graphing_view_drags_wires_and_nodes", graphing_view_drags_wires_and_nodes );
	into.add ( "graphing_view_edits_the_picked_node", graphing_view_edits_the_picked_node );
	into.add ( "graphing_view_measures_up", graphing_view_measures_up );

}