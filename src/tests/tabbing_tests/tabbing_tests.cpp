#include "tests/tabbing_tests/tabbing_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "tests/journal_tests/journal_tests.h"

void tests::tabbing_frames ( workshop::shell& made, float width, float height, int32_t count ) {

	gui::pointer_state pointer;

	for ( int32_t i = 0; i < count; i++ )
		workshop::shell_frame ( made, width, height, pointer );

}

int32_t tests::tabbing_icons ( const workshop::shell& made, bool& shown_kept ) {

	int32_t icons = 0;

	shown_kept = true;

	for ( const gui::node& one : made.ui.nodes ) {

		if ( one.kind != gui::node_kind::TAB )
			continue;

		icons += one.icon_only ? 1 : 0;
		shown_kept = shown_kept && !( one.selected && one.icon_only ) && ( !one.icon_only || one.tip == one.words );

	}

	return icons;

}

void tests::tabbing_tabs_shrink_to_icons_when_they_do_not_fit ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	bool kept = false;

	shell_bench_start ( bench );
	shell_bench_open ( bench );
	tabbing_frames ( made, 1920.0f, 1080.0f, 3 );
	report.expect ( tabbing_icons ( made, kept ) == 0, "with room, every tab shows its name" );

	tabbing_frames ( made, 760.0f, 560.0f, 3 );

	int32_t narrow = tabbing_icons ( made, kept );

	report.expect ( narrow > 0 && kept, "without room, the tabs not shown shrink to their icons, with their names as tips, and each group's shown tab keeps its name" );

	tabbing_frames ( made, 760.0f, 560.0f, 3 );
	report.expect ( tabbing_icons ( made, kept ) == narrow, "and they stay so from frame to frame without flickering" );

	tabbing_frames ( made, 1920.0f, 1080.0f, 3 );
	report.expect ( tabbing_icons ( made, kept ) == 0, "given room again, every name comes back" );

}

void tests::tabbing_tests ( suite& into ) {

	into.add ( "tabbing_tabs_shrink_to_icons_when_they_do_not_fit", tabbing_tabs_shrink_to_icons_when_they_do_not_fit );

}