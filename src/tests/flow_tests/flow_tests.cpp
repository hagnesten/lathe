#include "tests/flow_tests/flow_tests.h"
#include "tests/hearing_tests/hearing_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/toning_tests/toning_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/views/flow/flow.h"
#include "workshop/views/profiler/profiler.h"

void tests::flow_step ( mixing_bench& made, int32_t frames ) {

	mixing_mix ( made, frames );
	play::log_follow ( made.made.play.hearing );

}

void tests::flow_log_keeps_what_the_sound_did ( check& report ) {

	mixing_bench made;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nvoices 8 mixed 1\nbus world\nbus steps\n" ) )
		return;

	hearing_tone_file ( stock::path_join ( made.root, "tone.wav" ) );
	workshop::shell_act ( made.made, "play_start" );

	play::hearing_state& hearing = made.made.play.hearing;

	hearing.root = made.root;
	play::hearing_play ( hearing, "tone.wav", "steps", 0.1f, 1.0f );
	flow_step ( made, 4800 );
	play::hearing_play ( hearing, "tone.wav", "world", 1.0f, 1.0f );

	sound::voice_id loud = hearing.latest;

	flow_step ( made, 4800 );
	flow_step ( made, 4800 );
	hearing.mixer.stop ( loud );
	flow_step ( made, 4800 );
	flow_step ( made, 4800 );

	const stock::list < play::log_entry >& log = hearing.log.entries;
	const play::log_kind wanted [ 5 ] = { play::log_kind::STARTED, play::log_kind::STARTED, play::log_kind::UNHEARD, play::log_kind::ENDED, play::log_kind::HEARD };
	const char* buses [ 5 ] = { "steps", "world", "steps", "world", "steps" };
	int32_t met = 0;

	for ( const play::log_entry& one : log )
		if ( met < 5 && one.kind == wanted [ met ] && one.bus == buses [ met ] && one.name == "tone.wav" )
			met++;

	workshop::action_result all = workshop::actions_command ( made.registry, made.at, "sound_log find=tone.wav" );

	report.expect ( met == 5, stock::writer ( ).number ( met ).add ( " of the five were found in order:\n" ).add ( all.message ).take ( ).get ( ) );

	workshop::action_result ends = workshop::actions_command ( made.registry, made.at, "sound_log find=ended" );

	report.expect ( ends.fine && ends.message.find ( "tone.wav after 0." ) > 0 && ends.message.find ( "\n" ) < 0, ends.message.get ( ) );
	play::hearing_play ( hearing, "missing.wav", nullptr, 1.0f, 1.0f );
	flow_step ( made, 480 );
	flow_step ( made, 480 );

	workshop::action_result wrong = workshop::actions_command ( made.registry, made.at, "sound_log find=problem" );

	report.expect ( wrong.message.find ( "missing.wav" ) > 0 && wrong.message.find ( "\n" ) < 0, wrong.message.get ( ) );
	mixing_bench_close ( made );

}

void tests::flow_log_joins_what_is_asked_again ( check& report ) {

	play::sound_log log;

	for ( int32_t i = 0; i < 60; i++ )
		play::log_add ( log, i / 60.0, play::log_kind::ASKED, stock::text ( "level" ), stock::text ( "music" ), i * 0.5 );

	report.expect ( log.entries.count ( ) == 1 && log.entries [ 0 ].times == 60 && log.entries [ 0 ].value == 29.5, "a level set on every frame is one line with its count and last value" );
	play::log_add ( log, 2.0, play::log_kind::ASKED, stock::text ( "level" ), stock::text ( "music" ), 1.0 );
	report.same ( log.entries.count ( ), 2, "asked again after a rest it is a new one" );

	for ( int32_t i = 0; i < SOUND_LOG_KEPT * 2; i++ )
		play::log_add ( log, 3.0 + i, play::log_kind::STARTED, stock::text ( "a.wav" ), stock::text ( ) );

	report.expect ( log.entries.count ( ) <= SOUND_LOG_KEPT && log.entries.count ( ) >= SOUND_LOG_KEPT * 3 / 4 && log.entries.back ( ).second == 3.0 + SOUND_LOG_KEPT * 2 - 1, "the oldest lines make way for the newest" );

}

void tests::flow_lays_buses_toward_the_master ( check& report ) {

	mixing_bench made;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nbus world\nbus steps parent world\nbus guns parent world\nbus music\nbus echo\nsend steps echo level -6\n" ) )
		return;

	workshop::shell_act ( made.made, "mixer_page page=flow" );
	toning_show ( made, 1920.0f, 1080.0f, workshop::dock_view::MIXER );

	const sound::desk& laid = made.made.mixing.laid;
	workshop::flow_spot spots [ DESK_BUSES_MOST ];
	int32_t deepest = 0;
	int32_t rows = workshop::views_flow_lay ( laid, spots, deepest );
	int32_t world = sound::desk_find ( laid, "world" );
	int32_t steps = sound::desk_find ( laid, "steps" );

	report.expect ( rows == 4 && deepest == 2, "four buses without others in them take four rows, three columns deep" );
	report.expect ( spots [ steps ].depth == 2 && spots [ world ].depth == 1 && spots [ world ].row == 0.5f && spots [ 0 ].depth == 0, "a bus stands between those that play into it" );

	const gui::node* picture = flow_picture ( made );

	if ( report.expect ( picture != nullptr, "the flow is drawn" ) ) {

		float left = 0.0f;
		float top = 0.0f;

		workshop::views_flow_place ( spots [ steps ], deepest, picture->x + made.made.look.space_large, picture->y + made.made.look.space_large, left, top );
		mixing_pointer ( made, left + 20.0f, top + 20.0f, false );
		mixing_pointer ( made, left + 20.0f, top + 20.0f, true );
		mixing_pointer ( made, left + 20.0f, top + 20.0f, false );
		report.expect ( made.made.mixing.bus == "steps", "a click on a bus picks it" );

	}

	mixing_bench_close ( made );

}

void tests::flow_view_measures_up ( check& report ) {

	mixing_bench made;
	const float sizes [ 2 ] [ 2 ] = { { 1920.0f, 1080.0f }, { 1100.0f, 700.0f } };
	const char* pages [ 2 ] = { "mixer_page page=flow", "mixer_page page=log" };

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nbus world\neffect world delay\nbus steps parent world\nbus music\n" ) )
		return;

	hearing_tone_file ( stock::path_join ( made.root, "footsteps.wav" ) );
	workshop::shell_act ( made.made, "play_start" );
	made.made.play.hearing.root = made.root;

	for ( int32_t i = 0; i < 6; i++ ) {

		play::hearing_play ( made.made.play.hearing, "footsteps.wav", i % 2 ? "steps" : "music", 1.0f, 1.0f );
		flow_step ( made, 480 );

	}

	for ( const char* page : pages ) {

		workshop::shell_act ( made.made, page );

		for ( const auto& size : sizes ) {

			stock::writer said;

			toning_show ( made, size [ 0 ], size [ 1 ], workshop::dock_view::MIXER );

			int32_t notes = shell_audit_notes ( made.made, size [ 0 ], size [ 1 ], said );

			report.same ( notes, 0, said.empty ( ) ? "nothing is cut, overlaps or spills" : said.get ( ) );

		}

	}

	int32_t rows = 0;
	int32_t off = 0;
	const gui::node* heard = shell_node ( made.made, gui::node_kind::TEXT, "6 heard" );

	report.expect ( heard && heard->words == "6 heard" && !shell_node ( made.made, gui::node_kind::TEXT, "Mood" ), "in the smaller window the bar keeps only its short count" );

	for ( const gui::node& one : made.made.ui.nodes ) {

		if ( one.kind == gui::node_kind::TEXT && one.words == "footsteps.wav" )
			report.expect ( one.width >= workshop::views_profiler_measure ( made.made, "footsteps.wav" ) - 0.5f, stock::writer ( ).add ( "a short name is not cut in the log: " ).fixed ( static_cast < double > ( one.width ), 1 ).add ( " of " ).fixed ( static_cast < double > ( workshop::views_profiler_measure ( made.made, "footsteps.wav" ) ), 1 ).take ( ).get ( ) );

		if ( one.kind != gui::node_kind::TEXT || one.parent < 0 || made.made.ui.nodes [ one.parent ].height != made.made.look.control_height )
			continue;

		const gui::node& row = made.made.ui.nodes [ one.parent ];

		rows++;
		off += stock::abs ( one.y + one.height * 0.5f - row.y - row.height * 0.5f ) > 0.5f ? 1 : 0;

	}

	report.expect ( rows >= 6 * 4 && off == 0, stock::writer ( ).number ( rows ).add ( " words of the log are centered on their rows" ).take ( ).get ( ) );
	mixing_bench_close ( made );

}

const gui::node* tests::flow_picture ( const mixing_bench& made ) {

	for ( const gui::node& one : made.made.ui.nodes )
		if ( one.kind == gui::node_kind::VIEWPORT && one.draw == workshop::views_flow_draw )
			return &one;

	return nullptr;

}

void tests::flow_wires_stay_clear_of_the_boxes ( check& report ) {

	const char* words = "lathe mixer 1\nbus world\nbus steps parent world\nbus guns parent world\nbus voice\nbus room\nsend steps room level -10\nsend voice room level -16\nsend world room level -20\n";
	const float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
	sound::desk in;
	stock::text why;
	workshop::flow_spot spots [ DESK_BUSES_MOST ];
	stock::list < workshop::flow_wire > wires;
	stock::list < int32_t > from;
	stock::list < int32_t > onto;
	stock::list < bool > sending;
	graphics::canvas paint;
	int32_t deepest = 0;
	int32_t inside = 0;
	int32_t along = 0;
	int32_t crossed = 0;

	if ( !report.expect ( sound::desk_read ( words, stock::text ( words ).size ( ), in, why ), why.get ( ) ) )
		return;

	workshop::views_flow_lay ( in, spots, deepest );

	for ( int32_t b = 1; b < in.buses.count ( ); b++ ) {

		for ( int32_t s = -1; s < in.buses [ b ].sends.count ( ); s++ ) {

			int32_t to = s < 0 ? workshop::views_flow_parent ( in, b ) : sound::desk_find ( in, in.buses [ b ].sends [ s ].to.get ( ) );
			workshop::flow_wire wire = workshop::views_flow_wire ( spots, deepest, b, to, s >= 0, 0.0f, 0.0f );

			wires.push ( wire );
			from.push ( b );
			onto.push ( to );
			sending.push ( s >= 0 );

			for ( int32_t i = 1; i < 64; i++ ) {

				for ( int32_t e = 0; e < 2; e++ ) {

					float left = 0.0f;
					float top = 0.0f;
					float x = 0.0f;
					float y = 0.0f;

					workshop::views_flow_place ( spots [ e == 0 ? b : to ], deepest, 0.0f, 0.0f, left, top );
					workshop::views_flow_wire_at ( wire, i / 64.0f, x, y );
					inside += x > left + 0.5f && x < left + FLOW_BOX - 0.5f && y > top && y < top + FLOW_BOX_HEIGHT ? 1 : 0;

				}

			}

		}

	}

	report.same ( inside, 0, "no wire runs through the boxes it joins, a send to a bus in its own column included" );

	for ( int32_t s = 0; s < wires.count ( ); s++ ) {

		for ( int32_t o = 0; sending [ s ] && o < wires.count ( ); o++ ) {

			if ( sending [ o ] || from [ o ] == from [ s ] )
				continue;

			bool beside = wires [ s ].back && from [ o ] == onto [ s ];
			float near = beside ? 8.0f : 3.0f;
			float least = wires [ s ].back ? 0.85f : 0.5f;

			for ( int32_t i = 0; i < 128; i++ ) {

				for ( int32_t j = 0; j < 128; j++ ) {

					float at [ 8 ] = { };

					workshop::views_flow_wire_at ( wires [ s ], i / 128.0f, at [ 0 ], at [ 1 ] );
					workshop::views_flow_wire_at ( wires [ o ], j / 128.0f, at [ 2 ], at [ 3 ] );

					if ( stock::abs ( at [ 0 ] - at [ 2 ] ) > near || stock::abs ( at [ 1 ] - at [ 3 ] ) > near )
						continue;

					workshop::views_flow_wire_at ( wires [ s ], ( i + 1 ) / 128.0f, at [ 4 ], at [ 5 ] );
					workshop::views_flow_wire_at ( wires [ o ], ( j + 1 ) / 128.0f, at [ 6 ], at [ 7 ] );

					float ax = at [ 4 ] - at [ 0 ];
					float ay = at [ 5 ] - at [ 1 ];
					float bx = at [ 6 ] - at [ 2 ];
					float by = at [ 7 ] - at [ 3 ];
					float turn = stock::abs ( ax * by - ay * bx ) / stock::sqrt ( ( ax * ax + ay * ay ) * ( bx * bx + by * by ) );

					crossed++;
					along += beside || turn < least ? 1 : 0;

				}

			}

		}

	}

	report.expect ( along == 0 && crossed > 0, stock::writer ( ).add ( "a send meets another bus's output only to cross it, squarely when it runs in its own lane: " ).number ( along ).add ( " of " ).number ( crossed ).add ( " meeting points run along it" ).take ( ).get ( ) );
	graphics::canvas_begin ( paint, 400, 200 );

	int32_t before = paint.shapes.requests.count ( );

	workshop::views_flow_wire_draw ( paint, { 10.0f, 50.0f, 90.0f, 50.0f, false }, 2.0f, color );
	report.same ( paint.shapes.requests.count ( ) - before, 1, "a level wire is one line, so it has no seams" );

}

void tests::flow_lists_only_the_effects_that_run ( check& report ) {

	const char* words = "lathe mixer 1\nbus world\neffect world high_pass\neffect world low_pass off\nbus steps\neffect steps low_pass off\nbus music\n";
	sound::desk in;
	stock::text why;

	if ( !report.expect ( sound::desk_read ( words, stock::text ( words ).size ( ), in, why ), why.get ( ) ) )
		return;

	report.expect ( workshop::views_flow_effects ( in.buses [ 1 ] ) == "high_pass", "an effect that is off is left out" );
	report.expect ( workshop::views_flow_effects ( in.buses [ 2 ] ) == "Effects off", "a bus with every effect off says so" );
	report.expect ( workshop::views_flow_effects ( in.buses [ 3 ] ) == "No effects", "and one without any says that" );

}

const gui::node* tests::flow_rows ( const mixing_bench& made, int32_t& shown ) {

	const gui::node* list = nullptr;

	shown = 0;

	for ( const gui::node& one : made.made.ui.nodes ) {

		if ( one.kind != gui::node_kind::TEXT || !( one.words == "started" ) )
			continue;

		shown++;
		list = &made.made.ui.nodes [ made.made.ui.nodes [ one.parent ].parent ];

	}

	return list;

}

void tests::flow_log_scrolls_and_filters ( check& report ) {

	mixing_bench made;
	const char* lengthy = "sounds/weather/thunder_rolling_over_the_far_side_of_the_valley.wav";
	int32_t shown = 0;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nbus world\nbus steps\n" ) )
		return;

	workshop::shell_act ( made.made, "play_start" );

	play::sound_log& log = made.made.play.hearing.log;

	for ( int32_t i = 0; i < 60; i++ )
		play::log_add ( log, 7200.0 + static_cast < double > ( i ), play::log_kind::STARTED, stock::text ( i == 20 ? lengthy : i % 2 ? "step.wav" : "rain.wav" ), stock::text ( i % 2 ? "steps" : "world" ) );

	workshop::shell_act ( made.made, "mixer_page page=log" );
	mixing_pointer ( made, 0.0f, 0.0f, false );
	toning_show ( made, 1100.0f, 700.0f, workshop::dock_view::MIXER );

	const gui::node* list = flow_rows ( made, shown );

	if ( !report.same ( shown, 60, "every line has a row" ) ) {

		mixing_bench_close ( made );

		return;

	}

	float right = list->x + list->width;
	float held = list->scroll;
	int32_t uneven = 0;

	stock::writer said;

	report.expect ( list->content > list->height, "sixty lines are more than fit" );

	int32_t notes = shell_audit_notes ( made.made, 1100.0f, 700.0f, said );

	report.same ( notes, 0, said.empty ( ) ? "nothing spills, the long name included" : said.get ( ) );
	list = flow_rows ( made, shown );

	for ( const gui::node& one : made.made.ui.nodes ) {

		if ( one.kind != gui::node_kind::TEXT || one.parent < 0 || &made.made.ui.nodes [ one.parent ] == list || made.made.ui.nodes [ one.parent ].parent < 0 || &made.made.ui.nodes [ made.made.ui.nodes [ one.parent ].parent ] != list )
			continue;

		const gui::node& row = made.made.ui.nodes [ one.parent ];
		bool first = &made.made.ui.nodes [ row.first ] == &one;
		bool last = &made.made.ui.nodes [ row.last ] == &one;

		uneven += first && stock::abs ( one.x - row.x - made.made.look.space ) > 0.5f ? 1 : 0;
		uneven += last && one.cut_end ? 1 : 0;
		uneven += last && stock::abs ( row.x + row.width - one.x - one.width - made.made.look.space ) > 0.5f ? 1 : 0;
		uneven += one.x + one.width > right + 0.5f ? 1 : 0;

	}

	report.same ( uneven, 0, "every row starts and ends one space in from its edges, the one with the long name too" );

	gui::pointer_state pointer;

	pointer.x = list->x + 40.0f;
	pointer.y = list->y + 40.0f;
	pointer.inside = true;
	pointer.wheel = 5.0f;
	workshop::shell_frame ( made.made, 1100.0f, 700.0f, pointer );
	pointer.wheel = -5.0f;

	if ( flow_rows ( made, shown )->scroll == held )
		workshop::shell_frame ( made.made, 1100.0f, 700.0f, pointer );

	list = flow_rows ( made, shown );
	report.expect ( list && list->scroll != held, "the wheel moves the list" );

	const gui::node* field = nullptr;

	for ( const gui::node& one : made.made.ui.nodes )
		if ( one.kind == gui::node_kind::FIELD && one.hint == "Search" && one.parent >= 0 && list && one.parent == list->parent )
			field = &one;

	if ( report.expect ( field != nullptr, "the log has a search field" ) ) {

		mixing_click ( made, field );
		mixing_type ( made, "thunder" );
		flow_rows ( made, shown );
		report.same ( shown, 1, "typing in it leaves only the lines with those words" );

	}

	mixing_bench_close ( made );

}
void tests::flow_fills_its_room ( check& report ) {

	mixing_bench made;

	if ( !mixing_bench_open ( report, made, "lathe mixer 1\nbus world\nbus steps parent world\n" ) )
		return;

	workshop::shell_act ( made.made, "mixer_page page=flow" );
	toning_show ( made, 1600.0f, 900.0f, workshop::dock_view::MIXER );

	const gui::node* picture = flow_picture ( made );

	if ( report.expect ( picture != nullptr, "the flow is drawn" ) ) {

		const gui::node& across = made.made.ui.nodes [ picture->parent ];
		const gui::node& down = made.made.ui.nodes [ across.parent ];

		report.expect ( picture->y + picture->height >= down.y + down.height - 0.5f, stock::writer ( ).add ( "the picture reaches the bottom: " ).fixed ( static_cast < double > ( picture->y + picture->height ), 1 ).add ( " of " ).fixed ( static_cast < double > ( down.y + down.height ), 1 ).take ( ).get ( ) );
		report.expect ( picture->width <= across.width + 0.5f, stock::writer ( ).add ( "three columns fit the window Lathe opens with: " ).fixed ( static_cast < double > ( picture->width ), 1 ).add ( " of " ).fixed ( static_cast < double > ( across.width ), 1 ).take ( ).get ( ) );

	}

	mixing_bench_close ( made );

}

void tests::flow_tests ( suite& into ) {

	into.add ( "flow_log_keeps_what_the_sound_did", flow_log_keeps_what_the_sound_did );
	into.add ( "flow_log_joins_what_is_asked_again", flow_log_joins_what_is_asked_again );
	into.add ( "flow_lays_buses_toward_the_master", flow_lays_buses_toward_the_master );
	into.add ( "flow_view_measures_up", flow_view_measures_up );
	into.add ( "flow_wires_stay_clear_of_the_boxes", flow_wires_stay_clear_of_the_boxes );
	into.add ( "flow_fills_its_room", flow_fills_its_room );
	into.add ( "flow_lists_only_the_effects_that_run", flow_lists_only_the_effects_that_run );
	into.add ( "flow_log_scrolls_and_filters", flow_log_scrolls_and_filters );

}