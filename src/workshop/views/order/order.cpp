#include "workshop/views/order/order.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/scroller/scroller.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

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

	gui::field_hint ( ui, search, "Search systems" );
	gui::with_icon ( ui, search, gui::glyph::SEARCH, gui::tone::TEXT_DIM );
	gui::grow ( ui, search, 1.0f );
	gui::end ( ui );

	stock::text filter = ui.nodes [ search ].focused ? ui.editing : sheet.search;
	int32_t head = gui::row ( ui, "order head", made.look.space, made.look.space_small );
	bool started = ui.pointer.down && !ui.was_down;

	gui::size ( ui, gui::label ( ui, "Step", gui::tone::TEXT_DIM ), ORDER_STEP_WIDTH, 0.0f );
	gui::size ( ui, gui::label ( ui, "System", gui::tone::TEXT_DIM ), ORDER_NAME_WIDTH, 0.0f );

	int32_t waits = gui::label ( ui, "Waits for", gui::tone::TEXT_DIM );

	gui::grow ( ui, waits, 1.0f );
	ui.nodes [ waits ].cut_end = true;
	gui::end ( ui );
	ui.nodes [ head ].want_height = made.look.control_height;

	int32_t list = gui::scroller ( ui, "order rows", 0.0f );
	int32_t shown = 0;

	gui::grow ( ui, list, 1.0f );

	for ( int32_t p = 0; p < SCHEDULE_PHASES; p++ ) {

		bool named = false;

		for ( const world::order_row& one : sheet.rows [ p ] ) {

			if ( !filter.empty ( ) && !stock::contains_folded ( sheet.known.systems [ one.system ].name.get ( ), filter.get ( ) ) )
				continue;

			if ( !named ) {

				int32_t title = gui::row ( ui, "order phase", made.look.space, made.look.space_small, p );

				gui::align ( ui, title, gui::node_align::CENTER );
				ui.nodes [ title ].want_height = made.look.control_height;
				gui::label ( ui, world::phase_name ( static_cast < world::phase > ( p ) ), gui::tone::TEXT_DIM );
				gui::end ( ui );
				named = true;

			}

			views_order_row ( made, one, started );
			shown++;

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
	sheet.read = now;
	sheet.played = played;

	for ( const world::type_record& one : in->types.types )
		sheet.types.push ( one.name );

	for ( int32_t p = 0; p < SCHEDULE_PHASES; p++ )
		world::ordering_read ( sheet.known, *in, static_cast < world::phase > ( p ), sheet.rows [ p ] );

}

void workshop::views_order_row ( shell& made, const world::order_row& one, bool started ) {

	gui::context& ui = made.ui;
	order_sheet& sheet = made.order;
	const stock::text& name = sheet.known.systems [ one.system ].name;
	bool picked = sheet.picked == name;
	int32_t row = gui::row ( ui, name.get ( ), made.look.space, made.look.space_small );
	bool hovered = ui.nodes [ row ].hovered;
	stock::text after = views_order_after ( sheet, one );

	gui::align ( ui, row, gui::node_align::CENTER );
	ui.nodes [ row ].radius = made.look.radius;
	ui.nodes [ row ].fill = picked ? gui::tone::ACCENT_SOFT : hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
	ui.nodes [ row ].want_height = made.look.control_height;
	gui::size ( ui, gui::label ( ui, stock::writer ( ).number ( one.step + 1 ).take ( ).get ( ), gui::tone::TEXT_DIM ), ORDER_STEP_WIDTH, 0.0f );

	int32_t called = gui::label ( ui, name.get ( ), gui::tone::TEXT );

	gui::size ( ui, called, ORDER_NAME_WIDTH, 0.0f );
	ui.nodes [ called ].cut_end = true;
	gui::tip ( ui, called, name.get ( ) );

	int32_t words = gui::label ( ui, after.empty ( ) ? "Nothing" : after.get ( ), after.empty ( ) ? gui::tone::TEXT_DIM : gui::tone::TEXT );

	gui::grow ( ui, words, 1.0f );
	ui.nodes [ words ].cut_end = true;
	gui::tip ( ui, words, after.get ( ) );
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
	gui::size ( ui, gui::label ( ui, "", gui::tone::TEXT_DIM ), ORDER_STEP_WIDTH, 0.0f );

	int32_t called = gui::label ( ui, made.order.known.systems [ one.on ].name.get ( ), gui::tone::TEXT_DIM );

	gui::size ( ui, called, ORDER_NAME_WIDTH, 0.0f );
	ui.nodes [ called ].cut_end = true;

	int32_t words = gui::label ( ui, why.get ( ), gui::tone::TEXT_DIM );

	gui::grow ( ui, words, 1.0f );
	ui.nodes [ words ].cut_end = true;
	gui::tip ( ui, words, why.get ( ) );
	gui::end ( ui );

}

stock::text workshop::views_order_after ( const order_sheet& sheet, const world::order_row& one ) {

	stock::writer out;
	int32_t last = -1;

	for ( const world::order_wait& wait : one.waits ) {

		if ( wait.on == last )
			continue;

		out.add ( last >= 0 ? ", " : "" ).add ( sheet.known.systems [ wait.on ].name );
		last = wait.on;

	}

	return out.take ( );

}

stock::text workshop::views_order_reason ( const order_sheet& sheet, const world::order_wait& one ) {

	stock::writer out;

	out.add ( world::ordering_reason ( one.why ) );

	for ( int32_t i = 0; i < one.types.count ( ); i++ )
		if ( one.types [ i ] >= 0 && one.types [ i ] < sheet.types.count ( ) )
			out.add ( i == 0 ? ": " : ", " ).add ( sheet.types [ one.types [ i ] ] );

	return out.take ( );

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