#include "tests/narrating_tests/narrating_tests.h"
#include "stock/strings/writer/writer.h"

void tests::narrating_frame ( interface_bench& bench, int32_t order ) {

	bench.on.steer.order = order;
	gui::stage_begin ( bench.on, &bench.font, 1u, 640.0f, 480.0f );
	bench.screen.panel ( "options" );
	bench.screen.label ( "Options" );
	bench.screen.row ( "line" );
	bench.screen.button ( "Back" );
	bench.screen.check ( "Subtitles", bench.checked );
	bench.screen.end ( );
	bench.screen.slider ( "Volume", bench.volume, 0.0f, 1.0f );
	bench.screen.enabled ( false );
	bench.screen.button ( "Continue" );
	bench.screen.enabled ( true );
	bench.screen.end ( );
	gui::stage_end ( bench.on );

}

stock::text tests::narrating_said ( const stock::list < gui::narrated >& tree ) {

	stock::writer said;

	for ( const gui::narrated& one : tree )
		said.number ( one.parent ).letter ( ' ' ).add ( gui::narrating_line ( one ) ).letter ( '\n' );

	return said.take ( );

}

void tests::narrating_reads_every_widget ( check& report ) {

	interface_bench bench;
	stock::list < gui::narrated > tree;

	if ( !report.expect ( interface_bench_start ( bench ), "the pixel font opens" ) )
		return;

	gui::narrating_tree ( bench.on, tree );
	report.expect ( tree.empty ( ), "a stage that has drawn nothing reads as nothing" );
	bench.checked = true;
	narrating_frame ( bench, 0 );
	narrating_frame ( bench, 0 );
	gui::narrating_tree ( bench.on, tree );
	report.same ( narrating_said ( tree ), "-1 options\n0 Options\n0 Back, button\n0 Subtitles, check box, on\n0 Volume, slider, 50 percent\n0 Continue, button, not available\n", "each widget says its name, what it is and its value, and a row that only lays out is left out" );

	bool inside = true;

	for ( const gui::narrated& one : tree )
		inside = inside && one.width > 0.0f && one.height > 0.0f && one.x >= 0.0f && one.y >= 0.0f && one.x + one.width <= 640.0f && one.y + one.height <= 480.0f;

	report.expect ( inside, "and where it is on the screen" );

}

void tests::narrating_follows_the_focus ( check& report ) {

	const char* const wanted [ 4 ] = { "Back", "Subtitles", "Volume", "Back" };
	interface_bench bench;
	stock::list < gui::narrated > tree;

	if ( !report.expect ( interface_bench_start ( bench ), "the pixel font opens" ) )
		return;

	bench.on.styled.steer.wrap = true;
	narrating_frame ( bench, 0 );
	gui::narrating_tree ( bench.on, tree );
	report.same ( gui::narrating_focus ( tree ), NARRATING_NONE, "nothing has the focus at first" );

	for ( const char* name : wanted ) {

		narrating_frame ( bench, 1 );
		narrating_frame ( bench, 0 );
		gui::narrating_tree ( bench.on, tree );

		int32_t at = gui::narrating_focus ( tree );

		report.expect ( at >= 0 && tree [ at ].name == name, name );

	}

}

void tests::narrating_tests ( suite& into ) {

	into.add ( "narrating_reads_every_widget", narrating_reads_every_widget );
	into.add ( "narrating_follows_the_focus", narrating_follows_the_focus );

}