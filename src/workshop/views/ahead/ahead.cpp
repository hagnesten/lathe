#include "workshop/views/ahead/ahead.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/fold/fold.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::views_ahead ( shell& made ) {

	gui::context& ui = made.ui;
	ahead_sheet& sheet = made.ahead;

	ahead_read ( sheet, os::clock_now ( ) );

	int32_t box = gui::panel ( ui, "ahead", gui::tone::PANEL, made.look.space_small, made.look.space );

	gui::grow ( ui, box, 1.0f );

	if ( sheet.lines.empty ( ) ) {

		gui::label ( ui, made.play.playing ? "The game has not loaded any file ahead" : "Play the game to see the files it loads ahead", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	views_ahead_bar ( made );

	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
	bool wide = !before || before->width >= AHEAD_TRACK_LEAST;
	bool started = ui.pointer.down && !ui.was_down;
	stock::text root = made.at && made.at->game ? browsing_root ( *made.at->game ) : stock::text ( );
	stock::text filter = sheet.search;
	float name = wide ? AHEAD_NAME_WIDTH : stock::max ( before->width - AHEAD_STATE_WIDTH - AHEAD_NARROW_REST, AHEAD_NAME_LEAST );

	views_ahead_head ( made, wide, name );

	int32_t list = gui::scroller ( ui, "ahead rows", 0.0f );
	int32_t shown = 0;

	gui::grow ( ui, list, 1.0f );

	for ( int32_t g = 0; g < AHEAD_GROUPS; g++ ) {

		bool open = !filter.empty ( ) || ( sheet.folded & 1u << g ) == 0;
		bool named = false;

		for ( const content::held_line& one : sheet.lines ) {

			if ( ahead_group ( one ) != g || ( !filter.empty ( ) && !stock::contains_folded ( ahead_name ( root, one.path ).get ( ), filter.get ( ) ) ) )
				continue;

			if ( !named )
				views_ahead_group ( made, g, open );

			named = true;
			shown++;

			if ( open )
				views_ahead_row ( made, one, root, wide, name, started );

		}

	}

	if ( shown == 0 )
		gui::label ( ui, "No file matches the search", gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_ahead_bar ( shell& made ) {

	gui::context& ui = made.ui;
	ahead_sheet& sheet = made.ahead;
	int32_t bar = gui::row ( ui, "ahead bar", made.look.space );
	int32_t loading = 0;
	stock::writer counted;
	stock::text typed;

	for ( const content::held_line& one : sheet.lines )
		loading += one.state == content::held_state::WAITING ? 1 : 0;

	ui.nodes [ bar ].inset = made.look.space_small;
	gui::align ( ui, bar, gui::node_align::CENTER );
	counted.number ( sheet.lines.count ( ) ).add ( sheet.lines.count ( ) == 1 ? " file, " : " files, " );
	profiling_bytes ( counted, sheet.bytes );

	if ( loading > 0 )
		counted.add ( ", " ).number ( loading ).add ( " still loading" );

	gui::label ( ui, counted.get ( ), gui::tone::TEXT_DIM );

	int32_t search = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "ahead search", sheet.search.get ( ), typed ) ) )
		sheet.search = typed;

	if ( ui.nodes [ search ].focused )
		sheet.search = ui.editing;

	gui::field_hint ( ui, search, "Search" );
	gui::with_icon ( ui, search, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	gui::grow ( ui, search, 1.0f );
	gui::end ( ui );

}

void workshop::views_ahead_head ( shell& made, bool wide, float name ) {

	gui::context& ui = made.ui;
	int32_t head = gui::row ( ui, "ahead head", made.look.space, made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	ui.nodes [ head ].want_height = made.look.control_height;
	gui::size ( ui, gui::label ( ui, "File", gui::tone::TEXT_DIM ), AHEAD_ICON + made.look.space + name, 0.0f );

	if ( wide ) {

		gui::size ( ui, gui::label ( ui, "Size", gui::tone::TEXT_DIM ), AHEAD_SIZE_WIDTH, 0.0f );
		gui::size ( ui, gui::label ( ui, "When it loaded", gui::tone::TEXT_DIM ), AHEAD_TRACK_WIDTH, 0.0f );

	}

	gui::size ( ui, gui::label ( ui, "State", gui::tone::TEXT_DIM ), AHEAD_STATE_WIDTH, 0.0f );

	if ( wide ) {

		int32_t wanted = gui::label ( ui, "Wanted by", gui::tone::TEXT_DIM );

		gui::grow ( ui, wanted, 1.0f );
		ui.nodes [ wanted ].cut_end = true;

	}

	gui::end ( ui );

	int32_t rule = gui::row ( ui, "ahead rule" );

	gui::size ( ui, rule, 0.0f, 1.0f );
	ui.nodes [ rule ].fill = gui::tone::BORDER;
	gui::end ( ui );

}

void workshop::views_ahead_group ( shell& made, int32_t group, bool open ) {

	const char* told [ AHEAD_GROUPS ] = { "Shown by sprites and materials", "With their skeletons and clips", "Played by the game", "With every file they name", "Read by the game's own code" };
	stock::writer total;
	int64_t bytes = 0;
	int32_t count = 0;

	for ( const content::held_line& one : made.ahead.lines ) {

		if ( ahead_group ( one ) != group )
			continue;

		bytes += one.bytes;
		count++;

	}

	total.number ( count ).add ( count == 1 ? " file, " : " files, " );
	profiling_bytes ( total, bytes );

	if ( gui::fold ( made.ui, "ahead group", ahead_title ( group ), told [ group ], total.get ( ), open, group ) )
		made.ahead.folded ^= 1u << group;

}

gui::glyph workshop::views_ahead_icon ( int32_t group ) {

	const gui::glyph icons [ AHEAD_GROUPS ] = { gui::glyph::PICTURE, gui::glyph::BOX, gui::glyph::SOUND, gui::glyph::SCENE, gui::glyph::FILE };

	return icons [ group ];

}

void workshop::views_ahead_track ( shell& made, const content::held_line& one ) {

	gui::context& ui = made.ui;
	const ahead_sheet& sheet = made.ahead;
	double whole = static_cast < double > ( stock::max ( sheet.last - sheet.first, static_cast < int64_t > ( 1 ) ) );
	float share = stock::max ( static_cast < float > ( static_cast < double > ( one.took ) / whole ), AHEAD_BAR_LEAST );
	float ahead = stock::min ( static_cast < float > ( static_cast < double > ( one.began - sheet.first ) / whole ), 1.0f - share );
	int32_t track = gui::row ( ui, "ahead track" );

	gui::size ( ui, track, AHEAD_TRACK_WIDTH, AHEAD_BAR );
	ui.nodes [ track ].fill = gui::tone::CONTROL;
	ui.nodes [ track ].radius = AHEAD_BAR_RADIUS;

	if ( one.began > 0 ) {

		stock::writer said;

		said.fixed ( static_cast < double > ( one.took ) / 1.0e6, 1 ).add ( " ms, " ).fixed ( static_cast < double > ( one.began - sheet.first ) / 1.0e6, 1 ).add ( " ms after the first" );
		gui::tip ( ui, track, said.get ( ) );

		if ( ahead > 0.0f )
			gui::space ( ui, "earlier", ahead );

		int32_t bar = gui::row ( ui, "ahead bar" );

		gui::grow ( ui, bar, share );
		ui.nodes [ bar ].fill = one.state == content::held_state::FAILED ? gui::tone::DANGER : gui::tone::ACCENT;
		ui.nodes [ bar ].radius = AHEAD_BAR_RADIUS;
		gui::end ( ui );

		if ( ahead + share < 1.0f )
			gui::space ( ui, "later", 1.0f - ahead - share );

	}

	gui::end ( ui );

}

void workshop::views_ahead_row ( shell& made, const content::held_line& one, const stock::text& root, bool wide, float across, bool started ) {

	gui::context& ui = made.ui;
	ahead_sheet& sheet = made.ahead;
	stock::text name = ahead_name ( root, one.path );
	stock::text state = ahead_state ( one, sheet.read, sheet.grace );
	stock::text wanted = ahead_wanted ( one, root );
	stock::writer size;
	bool picked = sheet.picked == one.path;
	bool failed = one.state == content::held_state::FAILED;
	int32_t row = gui::row ( ui, one.path.get ( ), made.look.space, made.look.space_small );
	bool hovered = ui.nodes [ row ].hovered;

	if ( one.bytes > 0 )
		profiling_bytes ( size, one.bytes );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = picked ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;
	gui::icon ( ui, "kind", views_ahead_icon ( ahead_group ( one ) ), AHEAD_ICON, one.let_go > 0 ? gui::tone::TEXT_DIM : gui::tone::ACCENT );

	int32_t called = gui::label_name ( ui, name.get ( ), one.let_go > 0 ? gui::tone::TEXT_DIM : gui::tone::TEXT );

	gui::size ( ui, called, across, 0.0f );
	ui.nodes [ called ].cut_end = true;
	gui::tip ( ui, called, name.get ( ) );

	if ( wide ) {

		gui::size ( ui, gui::label ( ui, size.get ( ), gui::tone::TEXT_DIM ), AHEAD_SIZE_WIDTH, 0.0f );
		views_ahead_track ( made, one );

	}

	int32_t said = gui::label ( ui, failed ? "Cannot be read" : state.get ( ), failed ? gui::tone::DANGER : gui::tone::TEXT_DIM );

	gui::size ( ui, said, AHEAD_STATE_WIDTH, 0.0f );
	ui.nodes [ said ].cut_end = true;
	gui::tip ( ui, said, state.get ( ) );

	if ( wide ) {

		int32_t words = gui::label ( ui, wanted.get ( ), gui::tone::TEXT_DIM );

		gui::grow ( ui, words, 1.0f );
		ui.nodes [ words ].cut_end = true;
		gui::tip ( ui, words, wanted.get ( ) );

	}

	gui::end ( ui );

	if ( started && hovered )
		sheet.picked = picked ? stock::text ( ) : one.path;

	if ( !picked )
		return;

	if ( one.wanted > one.by.count ( ) )
		views_ahead_by ( made, "The game", true, -1 );

	for ( int32_t i = 0; i < one.by.count ( ); i++ )
		views_ahead_by ( made, ahead_name ( root, one.by [ i ] ).get ( ), false, i );

}

void workshop::views_ahead_by ( shell& made, const char* name, bool game, int32_t index ) {

	gui::context& ui = made.ui;
	int32_t row = gui::row ( ui, "ahead by", made.look.space, made.look.space_small, index + 1 );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].want_height = made.look.control_height;
	ui.nodes [ row ].inset = AHEAD_ICON + made.look.space + made.look.space_small;
	gui::icon ( ui, "wants", game ? gui::glyph::GAME : gui::glyph::LINK, AHEAD_ICON, gui::tone::TEXT_DIM );

	int32_t called = gui::label ( ui, name, gui::tone::TEXT_DIM );

	gui::grow ( ui, called, 1.0f );
	ui.nodes [ called ].cut_end = true;
	gui::end ( ui );

}