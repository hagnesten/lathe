#include "workshop/views/panes/panes.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/field/field.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/number/number.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/slider/slider.h"
#include "play/telling/telling.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "workshop/errands/errands.h"
#include "workshop/naming/naming.h"
#include "workshop/pinning/pinning.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/pins/pins.h"
#include "world/lines/lines.h"

workshop::pane_visit::~pane_visit ( ) {

	for ( stock::text* one : said )
		stock::destroy ( one );

}

void workshop::views_panes ( shell& made ) {

	gui::context& ui = made.ui;
	const world::world* in = shell_world ( made );
	stock::list < stock::text > names;
	stock::list < stock::text > titles;

	paning_list ( names, titles );

	int32_t now = names.find ( made.panes.shown );
	int32_t whole = gui::column ( ui, "game windows", made.look.space_small, made.look.space_small );

	gui::grow ( ui, whole, 1.0f );

	if ( names.empty ( ) || !in ) {

		gui::paragraph ( ui, "This game's code draws no windows. A function marked lathe::window makes one.", gui::tone::TEXT_DIM );
		gui::end ( ui );

		return;

	}

	if ( now < 0 )
		now = 0;

	if ( names.count ( ) > 1 ) {

		int32_t picked = now;

		if ( gui::choice ( ui, "window", titles [ now ].get ( ), titles, picked ) && picked >= 0 && picked < names.count ( ) )
			now = picked;

	}

	made.panes.shown = names [ now ];

	const code::errand* one = code::errands_find ( names [ now ] );

	gui::scroller ( ui, one->name.get ( ), made.look.space_small );

	if ( !one->tip.empty ( ) )
		gui::paragraph ( ui, one->tip.get ( ), gui::tone::TEXT_DIM );

	pane_visit visit;

	visit.made = &made;
	visit.in = in;
	views_panes_draw ( visit, *one, nullptr );
	gui::end ( ui );
	gui::end ( ui );

}

bool workshop::views_panes_inspect ( shell& made, const world::world& in, world::entity one, int32_t type, inspector_keying& keying, stock::text& pending ) {

	const code::errand* own = made.chosen.count ( ) <= 1 ? paning_inspector ( in.types.types [ type ].name ) : nullptr;
	const uint8_t* cell = own ? world::world_read ( in, one, type ) : nullptr;
	int32_t size = in.types.types [ type ].size;
	stock::list < uint64_t > copy;
	pane_visit visit;

	if ( !cell )
		return false;

	copy.resize ( size / 8 + 1 );
	stock::bytes_copy ( copy.data ( ), cell, size );

	const void* parts [ 1 ] = { copy.data ( ) };

	visit.made = &made;
	visit.in = &in;
	visit.owner = one;
	visit.type = type;
	visit.keying = &keying;
	visit.pending = &pending;
	gui::column ( made.ui, own->name.get ( ), INSPECTOR_ROW_GAP );
	views_panes_draw ( visit, *own, parts );
	gui::end ( made.ui );

	return true;

}

void workshop::views_panes_draw ( pane_visit& visit, const code::errand& one, const void* const* parts ) {

	lathe::pane_calls calls;
	lathe::pane pane;

	views_panes_calls ( calls );
	visit.pane = one.name;
	pane.calls = &calls;
	pane.self = &visit;
	one.show ( pane, parts );

	for ( ; visit.rows > 0; visit.rows-- )
		gui::end ( visit.made->ui );

}

void workshop::views_panes_settle ( shell& made ) {

	if ( made.panes.lines.empty ( ) )
		return;

	stock::list < pane_line > lines = stock::move ( made.panes.lines );

	made.panes.lines = stock::list < pane_line > ( );

	for ( const pane_line& one : lines ) {

		action_result done = shell_act ( made, one.line.get ( ) );

		paning_words ( made.panes.answers, one.pane, "answer", "" )->value = done.fine && !done.value.empty ( ) ? done.value : done.message;

	}

}

void workshop::views_panes_calls ( lathe::pane_calls& out ) {

	out.words = views_panes_words;
	out.button = views_panes_button;
	out.check = views_panes_check;
	out.number = views_panes_number;
	out.text = views_panes_text;
	out.choice = views_panes_choice;
	out.row = views_panes_side;
	out.keep = views_panes_keep;
	out.run = views_panes_run;
	out.answer = views_panes_answer;
	out.selected_count = views_panes_count;
	out.selected = views_panes_selected;
	out.find = views_panes_find;
	out.found = views_panes_found;
	out.name = views_panes_name;
	out.read = views_panes_read;
	out.playing = views_panes_playing;
	out.owner = views_panes_owner;
	out.field = views_panes_field;
	out.set = views_panes_set;

}

const char* workshop::views_panes_said ( pane_visit& visit, const stock::text& words ) {

	stock::text* kept = stock::create < stock::text > ( stock::memory_tag::EDITOR );

	*kept = words;
	visit.said.push ( kept );

	return kept->get ( );

}

bool workshop::views_panes_full ( pane_visit& visit ) {

	return visit.index++ >= PANES_ROWS_MOST;

}

int32_t workshop::views_panes_row ( pane_visit& visit, const char* title ) {

	gui::context& ui = visit.made->ui;
	int32_t row = gui::row ( ui, stock::writer ( ).add ( "row " ).number ( visit.index ).get ( ), visit.made->look.space );

	gui::align ( ui, row, gui::node_align::CENTER );

	if ( visit.rows > 0 )
		gui::grow ( ui, row, 1.0f );

	int32_t name = gui::label_name ( ui, title ? title : "", gui::tone::TEXT_DIM );

	if ( visit.rows == 0 )
		gui::size ( ui, name, PANES_NAME_WIDTH, 0.0f );

	gui::keep_start ( ui, name );
	ui.nodes [ name ].cut_end = true;
	ui.nodes [ name ].tip = stock::text ( title ? title : "" );

	return row;

}

void workshop::views_panes_words ( void* self, lathe::pane_look look, const char* words, const lathe::report_value* given, int32_t count ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );
	stock::writer said;
	gui::tone ink = gui::tone::TEXT;

	if ( views_panes_full ( visit ) )
		return;

	play::telling_write ( *visit.in, words ? words : "", given, count, said );

	if ( look == lathe::pane_look::QUIET )
		ink = gui::tone::TEXT_DIM;
	else if ( look == lathe::pane_look::WARNING )
		ink = gui::tone::WARNING;
	else if ( look == lathe::pane_look::FAULT )
		ink = gui::tone::DANGER;

	stock::text line = said.take ( );

	if ( look != lathe::pane_look::HEADING && visit.rows == 0 ) {

		gui::column ( visit.made->ui, stock::writer ( ).add ( "words " ).number ( visit.index ).get ( ) );
		gui::paragraph ( visit.made->ui, line.get ( ), ink );
		gui::end ( visit.made->ui );

		return;

	}

	int32_t at = gui::label_name ( visit.made->ui, line.get ( ), ink, visit.index );

	gui::keep_start ( visit.made->ui, at );

	if ( look == lathe::pane_look::HEADING )
		visit.made->ui.nodes [ at ].fill = gui::tone::RAISED;

}

bool workshop::views_panes_button ( void* self, const char* title ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );

	return !views_panes_full ( visit ) && gui::button ( visit.made->ui, title && title [ 0 ] ? title : " ", visit.index );

}

bool workshop::views_panes_check ( void* self, const char* title, bool value ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );

	if ( views_panes_full ( visit ) )
		return false;

	views_panes_row ( visit, title );

	bool changed = gui::check ( visit.made->ui, "value", value );

	gui::end ( visit.made->ui );

	return changed;

}

bool workshop::views_panes_number ( void* self, const char* title, double* value, double least, double most, bool slides ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );
	gui::context& ui = visit.made->ui;

	if ( !value || views_panes_full ( visit ) )
		return false;

	double typed = *value;
	bool changed = false;

	views_panes_row ( visit, title );

	if ( slides && most > least ) {

		int32_t at = ui.nodes.count ( );

		changed = gui::slider ( ui, "slide", *value, least, most, typed );
		gui::grow ( ui, at, 1.0f );

	}

	stock::text exact = stock::writer ( ).real ( changed ? typed : *value ).take ( );
	double entered = typed;
	int32_t at = ui.nodes.count ( );
	int32_t done = gui::number ( ui, "value", views_inspector_short ( exact, typed ).get ( ), typed, PANES_STEP, entered );

	gui::grow ( ui, at, 1.0f );
	gui::end ( ui );

	if ( done == NUMBER_DRAGGING || done == NUMBER_DONE ) {

		typed = entered;
		changed = true;

	}

	typed = stock::clamp ( typed, least, stock::max ( least, most ) );

	if ( !changed || typed == *value )
		return false;

	*value = typed;

	return true;

}

const char* workshop::views_panes_text ( void* self, const char* title, const char* fallback ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );
	gui::context& ui = visit.made->ui;
	pane_words* kept = paning_words ( visit.made->panes.words, visit.pane, title ? title : "", fallback ? fallback : "" );

	if ( !views_panes_full ( visit ) ) {

		stock::text typed;

		views_panes_row ( visit, title );

		int32_t at = ui.nodes.count ( );

		if ( gui::field_kept ( gui::text_field ( ui, "value", kept->value.get ( ), typed ) ) )
			kept->value = typed;

		gui::grow ( ui, at, 1.0f );
		gui::end ( ui );

	}

	return views_panes_said ( visit, kept->value );

}

int32_t workshop::views_panes_choice ( void* self, const char* title, const char* const* names, int32_t count, int32_t now ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );
	gui::context& ui = visit.made->ui;
	stock::list < stock::text > options;
	int32_t picked = now;

	if ( count <= 0 || !names || views_panes_full ( visit ) )
		return now;

	for ( int32_t i = 0; i < count; i++ )
		options.push ( stock::text ( names [ i ] ? names [ i ] : "" ) );

	views_panes_row ( visit, title );

	int32_t at = ui.nodes.count ( );
	bool changed = gui::choice ( ui, "value", now >= 0 && now < count ? options [ now ].get ( ) : "", options, picked );

	gui::grow ( ui, at, 1.0f );
	gui::end ( ui );

	return changed && picked >= 0 && picked < count ? picked : now;

}

void workshop::views_panes_side ( void* self, bool begins ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );

	if ( !begins ) {

		if ( visit.rows > 0 ) {

			visit.rows--;
			gui::end ( visit.made->ui );

		}

		return;

	}

	int32_t row = gui::row ( visit.made->ui, stock::writer ( ).add ( "side " ).number ( visit.index++ ).get ( ), visit.made->look.space );

	gui::align ( visit.made->ui, row, gui::node_align::CENTER );
	visit.rows++;

}

double* workshop::views_panes_keep ( void* self, const char* key, double fallback, bool shared ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );

	return paning_keep ( visit.made->panes, shared ? stock::text ( ) : visit.pane, key ? key : "", fallback );

}

void workshop::views_panes_run ( void* self, const char* command, const lathe::report_value* given, int32_t count ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );

	if ( visit.made->panes.lines.count ( ) < PANING_LINES_MOST )
		visit.made->panes.lines.push ( { visit.pane, errands_command ( *visit.in, command ? command : "", given, count ) } );

}

const char* workshop::views_panes_answer ( void* self ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );

	return views_panes_said ( visit, paning_words ( visit.made->panes.answers, visit.pane, "answer", "" )->value );

}

int32_t workshop::views_panes_count ( void* self ) {

	const shell& made = *static_cast < pane_visit* > ( self )->made;

	return made.chosen.count ( ) > 0 ? made.chosen.count ( ) : made.selected ? 1 : 0;

}

uint64_t workshop::views_panes_selected ( void* self, int32_t index ) {

	const shell& made = *static_cast < pane_visit* > ( self )->made;

	if ( made.chosen.empty ( ) )
		return index == 0 ? made.selected : 0;

	return index >= 0 && index < made.chosen.count ( ) ? made.chosen [ index ] : 0;

}

int32_t workshop::views_panes_find ( void* self, const char* component ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );
	const world::world& in = *visit.in;
	int32_t type = world::types_find ( in.types, component ? component : "" );

	visit.found.clear ( );

	for ( int32_t index = 0; type >= 0 && index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) && world::world_has ( in, one, type ) )
			visit.found.push ( world::scene_key ( in, one ) );

	}

	return visit.found.count ( );

}

uint64_t workshop::views_panes_found ( void* self, int32_t index ) {

	const stock::list < uint64_t >& found = static_cast < pane_visit* > ( self )->found;

	return index >= 0 && index < found.count ( ) ? found [ index ] : 0;

}

const char* workshop::views_panes_name ( void* self, uint64_t id ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );
	world::entity one = id ? world::scenes_find ( *visit.in, id ) : world::entity ( );

	return views_panes_said ( visit, one.valid ( ) ? naming_title ( *visit.in, one ) : stock::text ( ) );

}

const char* workshop::views_panes_read ( void* self, uint64_t id, const char* field ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );
	const world::world& in = *visit.in;
	world::entity one = id ? world::scenes_find ( in, id ) : world::entity ( );
	int32_t type = -1;
	int32_t at = -1;

	if ( !one.valid ( ) || !pinning_known ( in, stock::text ( field ? field : "" ), type, at ) || !world::world_has ( in, one, type ) )
		return "";

	const uint8_t* cell = world::world_read ( in, one, type );
	const world::field_record& record = in.types.types [ type ].fields [ at ];

	return cell ? views_panes_said ( visit, views_field_text ( in, record, cell + record.offset ) ) : "";

}

bool workshop::views_panes_playing ( void* self ) {

	return static_cast < pane_visit* > ( self )->made->play.playing;

}

uint64_t workshop::views_panes_owner ( void* self ) {

	const pane_visit& visit = *static_cast < pane_visit* > ( self );

	return visit.owner.valid ( ) ? world::scene_key ( *visit.in, visit.owner ) : 0;

}

void workshop::views_panes_field ( void* self, const char* name ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );
	const world::world& in = *visit.in;

	if ( !visit.keying || !visit.pending || views_panes_full ( visit ) )
		return;

	const world::type_record& record = in.types.types [ visit.type ];
	const uint8_t* cell = world::world_read ( in, visit.owner, visit.type );

	for ( int32_t i = 0; cell && i < record.fields.count ( ); i++ )
		if ( ( !name || !name [ 0 ] || record.fields [ i ].name == name ) && !views_pins_holds ( *visit.made, record, record.fields [ i ] ) )
			views_inspector_field ( *visit.made, in, visit.owner, visit.type, record.fields [ i ], cell, *visit.keying, *visit.pending );

}

void workshop::views_panes_set ( void* self, const char* field, const lathe::report_value* value ) {

	pane_visit& visit = *static_cast < pane_visit* > ( self );

	if ( !visit.pending || !field || !value )
		return;

	stock::text key = pinning_key ( visit.in->types.types [ visit.type ].name, stock::text ( field ) );

	*visit.pending = views_field_line ( *visit.made, key.get ( ), errands_value ( *visit.in, *value ) );

}