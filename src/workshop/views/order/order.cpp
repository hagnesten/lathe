#include "workshop/views/order/order.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/fold/fold.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/scroller/scroller.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/beside/beside.h"

void workshop::views_order ( shell& made ) {

	gui::context& ui = made.ui;
	order_sheet& sheet = made.order;

	views_order_read ( made, os::clock_now ( ) );

	int32_t box = gui::panel ( ui, "order", gui::tone::PANEL, made.look.space_small, made.look.space );

	gui::grow ( ui, box, 1.0f );

	if ( sheet.known.systems.empty ( ) || !sheet.known.built ) {

		gui::label ( ui, sheet.known.systems.empty ( ) ? "Open a project to see the order its systems run in" : sheet.known.problem.get ( ), gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	int32_t bar = gui::row ( ui, "order bar", made.look.space );
	int32_t widest = views_order_widest ( sheet );
	stock::writer counted;
	stock::text typed;

	ui.nodes [ bar ].inset = made.look.space;
	gui::align ( ui, bar, gui::node_align::CENTER );
	counted.number ( sheet.known.systems.count ( ) ).add ( " systems, at most " ).number ( widest ).add ( " at the same time" );
	gui::label ( ui, counted.get ( ), gui::tone::TEXT_DIM );

	int32_t search = ui.nodes.count ( );

	if ( gui::field_kept ( gui::text_field ( ui, "order search", sheet.search.get ( ), typed ) ) )
		sheet.search = typed;

	gui::field_hint ( ui, search, "Search" );
	gui::with_icon ( ui, search, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	gui::grow ( ui, search, 1.0f );
	gui::end ( ui );

	stock::text filter = ui.nodes [ search ].focused ? ui.editing : sheet.search;
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ box ].id );
	bool wide = !before || before->width >= ORDER_TRACK_LEAST;
	bool started = ui.pointer.down && !ui.was_down;

	views_order_head ( made, wide );

	int32_t list = gui::scroller ( ui, "order rows", 0.0f );
	int32_t shown = 0;

	gui::grow ( ui, list, 1.0f );

	for ( int32_t p = 0; p < SCHEDULE_PHASES; p++ ) {

		int32_t steps = views_order_steps ( sheet.rows [ p ] );
		bool open = !filter.empty ( ) || ( sheet.folded & 1u << p ) == 0;
		bool named = false;

		for ( int32_t i = 0; i < sheet.rows [ p ].count ( ); i++ ) {

			if ( !filter.empty ( ) && !stock::contains_folded ( sheet.known.systems [ sheet.rows [ p ] [ i ].system ].name.get ( ), filter.get ( ) ) )
				continue;

			if ( !named )
				views_order_phase ( made, p, steps, open );

			named = true;
			shown++;

			if ( open )
				views_order_row ( made, p, i, steps, wide, started );

		}

	}

	if ( shown == 0 )
		gui::label ( ui, "No system matches the search", gui::tone::TEXT_DIM );

	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_order_read ( shell& made, int64_t now ) {

	order_sheet& sheet = made.order;
	const world::world* in = shell_world ( made );
	bool played = made.play.playing && made.play.in;

	if ( !in ) {

		sheet = order_sheet ( );

		return;

	}

	if ( sheet.read != 0 && sheet.played == played && now - sheet.read < ORDER_FRESH )
		return;

	play::play_systems_known ( *in, played ? &made.play.plan : made.authoring_plan, sheet.known );
	world::schedule_build ( sheet.known );
	sheet.types.clear ( );
	sheet.shut.clear ( );
	sheet.read = now;
	sheet.played = played;

	for ( const world::system_record& one : sheet.known.systems )
		sheet.shut.push ( played && !world::beside_live ( *in, one.scene ) ? 1 : 0 );

	for ( const world::type_record& one : in->types.types )
		sheet.types.push ( one.name );

	for ( int32_t p = 0; p < SCHEDULE_PHASES; p++ ) {

		world::ordering_read ( sheet.known, *in, static_cast < world::phase > ( p ), sheet.rows [ p ] );
		views_order_direct ( sheet.known, sheet.rows [ p ], sheet.after [ p ] );

	}

}

void workshop::views_order_direct ( const world::schedule& known, const stock::list < world::order_row >& rows, stock::list < stock::text >& out ) {

	stock::list < int32_t > places;

	out.clear ( );
	places.fill ( known.systems.count ( ), -1 );

	for ( int32_t i = 0; i < rows.count ( ); i++ )
		places [ rows [ i ].system ] = i;

	for ( const world::order_row& one : rows ) {

		stock::list < uint8_t > through;
		stock::writer words;
		int32_t last = -1;

		through.fill ( known.systems.count ( ), 0 );

		for ( const world::order_wait& wait : one.waits )
			if ( places [ wait.on ] >= 0 )
				for ( const world::order_wait& further : rows [ places [ wait.on ] ].waits )
					through [ further.on ] = 1;

		for ( const world::order_wait& wait : one.waits ) {

			if ( wait.on == last || through [ wait.on ] )
				continue;

			words.add ( last >= 0 ? ", " : "" ).add ( known.systems [ wait.on ].name );
			last = wait.on;

		}

		out.push ( words.take ( ) );

	}

}

void workshop::views_order_head ( shell& made, bool wide ) {

	gui::context& ui = made.ui;
	int32_t head = gui::row ( ui, "order head", made.look.space, made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	ui.nodes [ head ].want_height = made.look.control_height;
	ui.nodes [ head ].fill = gui::tone::RAISED;
	ui.nodes [ head ].ruled = true;
	gui::size ( ui, gui::label ( ui, "System", gui::tone::TEXT_DIM ), ORDER_ICON + made.look.space + ORDER_NAME_WIDTH, 0.0f );

	if ( wide )
		gui::size ( ui, gui::label ( ui, "When it runs", gui::tone::TEXT_DIM ), ORDER_TRACK_WIDTH, 0.0f );

	int32_t after = gui::label ( ui, "Starts after", gui::tone::TEXT_DIM );

	gui::grow ( ui, after, 1.0f );
	ui.nodes [ after ].cut_end = true;
	gui::end ( ui );

}

void workshop::views_order_phase ( shell& made, int32_t phase, int32_t steps, bool open ) {

	const char* titles [ SCHEDULE_PHASES ] = { "Input", "Before tick", "Tick", "After tick", "Frame", "Draw", "Before swap", "After swap" };
	const char* told [ SCHEDULE_PHASES ] = { "Reads what the players press", "Ahead of the rules", "The rules of the game", "Once the rules are done", "Once for every picture", "Puts the picture together", "In the old code, before new code takes over", "In the new code, once it has taken over" };
	int32_t count = made.order.rows [ phase ].count ( );
	stock::writer total;

	total.number ( count ).add ( count == 1 ? " system in " : " systems in " ).number ( steps ).add ( steps == 1 ? " step" : " steps" );

	if ( gui::fold ( made.ui, "order phase", titles [ phase ], told [ phase ], total.get ( ), open, phase ) )
		made.order.folded ^= 1u << phase;

}

void workshop::views_order_track ( shell& made, int32_t step, int32_t steps, gui::tone fill ) {

	gui::context& ui = made.ui;
	int32_t track = gui::row ( ui, "order track" );

	gui::size ( ui, track, ORDER_TRACK_WIDTH, ORDER_BAR );
	ui.nodes [ track ].fill = gui::tone::CONTROL;
	ui.nodes [ track ].radius = ORDER_BAR_RADIUS;

	if ( step > 0 )
		gui::space ( ui, "earlier", static_cast < float > ( step ) );

	int32_t bar = gui::row ( ui, "order bar" );

	gui::grow ( ui, bar, 1.0f );
	ui.nodes [ bar ].fill = fill;
	ui.nodes [ bar ].radius = ORDER_BAR_RADIUS;
	gui::end ( ui );

	if ( step + 1 < steps )
		gui::space ( ui, "later", static_cast < float > ( steps - step - 1 ) );

	gui::end ( ui );

}

void workshop::views_order_row ( shell& made, int32_t phase, int32_t at, int32_t steps, bool wide, bool started ) {

	gui::context& ui = made.ui;
	order_sheet& sheet = made.order;
	const world::order_row& one = sheet.rows [ phase ] [ at ];
	const world::system_record& system = sheet.known.systems [ one.system ];
	const stock::text& name = system.name;
	const stock::text& after = sheet.after [ phase ] [ at ];
	bool own = system.module >= 0;
	bool shut = sheet.shut [ one.system ] != 0;
	bool picked = sheet.picked == name;
	int32_t row = gui::row ( ui, name.get ( ), made.look.space, made.look.space_small );
	bool hovered = ui.nodes [ row ].hovered;

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].ruled = true;
	ui.nodes [ row ].fill = picked ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;

	int32_t mark = gui::icon ( ui, "owner", own ? gui::glyph::CODE : gui::glyph::SETTINGS, ORDER_ICON, own && !shut ? gui::tone::ACCENT : gui::tone::TEXT_DIM );

	gui::tip ( ui, mark, own ? "The game's own" : "Part of Lathe" );

	int32_t called = gui::label_name ( ui, name.get ( ), shut ? gui::tone::TEXT_DIM : gui::tone::TEXT );

	gui::size ( ui, called, ORDER_NAME_WIDTH, 0.0f );
	ui.nodes [ called ].cut_end = true;
	gui::tip ( ui, called, name.get ( ) );

	if ( wide )
		views_order_track ( made, one.step, steps, own && !shut ? gui::tone::ACCENT : gui::tone::TEXT_DIM );

	int32_t words = gui::label ( ui, after.empty ( ) ? "Runs first" : after.get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, words, 1.0f );
	ui.nodes [ words ].cut_end = true;
	gui::tip ( ui, words, after.get ( ) );

	if ( !system.scene_file.empty ( ) ) {

		stock::writer told;

		told.add ( shut ? "Waits until this scene is open: " : "Runs only in this scene: " ).add ( system.scene_file );
		gui::icon ( ui, "scene", gui::glyph::SCENE, ORDER_ICON, gui::tone::TEXT_DIM );

		int32_t scene = gui::label ( ui, stock::path_stem ( system.scene_file ).get ( ), gui::tone::TEXT_DIM );

		gui::size ( ui, scene, ORDER_SCENE_WIDTH, 0.0f );
		ui.nodes [ scene ].cut_end = true;
		gui::tip ( ui, scene, told.get ( ) );

	}

	gui::end ( ui );

	if ( started && hovered )
		sheet.picked = picked ? stock::text ( ) : name;

	if ( picked )
		for ( int32_t i = 0; i < one.waits.count ( ); i++ )
			views_order_wait ( made, one.waits [ i ], i );

}

void workshop::views_order_wait ( shell& made, const world::order_wait& one, int32_t index ) {

	gui::context& ui = made.ui;
	stock::text why = views_order_reason ( made.order, one );
	int32_t row = gui::row ( ui, "order wait", made.look.space, made.look.space_small, index );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].want_height = made.look.control_height;
	ui.nodes [ row ].inset = ORDER_ICON + made.look.space + made.look.space_small;
	gui::icon ( ui, "waits", gui::glyph::LINK, ORDER_ICON, gui::tone::TEXT_DIM );

	int32_t called = gui::label_name ( ui, made.order.known.systems [ one.on ].name.get ( ), gui::tone::TEXT_DIM );

	gui::size ( ui, called, ORDER_NAME_WIDTH, 0.0f );
	ui.nodes [ called ].cut_end = true;

	int32_t words = gui::label ( ui, why.get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, words, 1.0f );
	ui.nodes [ words ].cut_end = true;
	gui::tip ( ui, words, why.get ( ) );
	gui::end ( ui );

}

stock::text workshop::views_order_reason ( const order_sheet& sheet, const world::order_wait& one ) {

	stock::writer out;

	out.add ( world::ordering_reason ( one.why ) );

	for ( int32_t i = 0; i < one.types.count ( ); i++ )
		if ( one.types [ i ] >= 0 && one.types [ i ] < sheet.types.count ( ) )
			out.add ( i == 0 ? ": " : ", " ).add ( sheet.types [ one.types [ i ] ] );

	return out.take ( );

}

int32_t workshop::views_order_steps ( const stock::list < world::order_row >& rows ) {

	int32_t steps = 0;

	for ( const world::order_row& one : rows )
		steps = stock::max ( steps, one.step + 1 );

	return steps;

}

int32_t workshop::views_order_widest ( const order_sheet& sheet ) {

	int32_t widest = 0;

	for ( const stock::list < world::order_row >& rows : sheet.rows ) {

		for ( const world::order_row& one : rows ) {

			int32_t beside = 0;

			for ( const world::order_row& other : rows )
				beside += other.step == one.step ? 1 : 0;

			widest = stock::max ( widest, beside );

		}

	}

	return widest;

}