#include "workshop/views/sketches/sketches.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/button/button.h"
#include "gui/widgets/check/check.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/fold/fold.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/scroller/scroller.h"
#include "gui/widgets/selectable/selectable.h"
#include "play/sketch_looks/sketch_looks.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"
#include "workshop/choosing/choosing.h"
#include "workshop/sketchbook/sketchbook.h"
#include "workshop/views/network/network.h"
#include "workshop/views/physics/physics.h"
#include "workshop/views/scene/scene.h"

void workshop::views_sketches ( shell& made ) {

	gui::context& ui = made.ui;
	const gui::node* last = gui::nodes_before ( ui, ui.nodes [ ui.open.back ( ) ].id );
	bool narrow = last && last->width < SKETCHES_NARROW;
	int32_t box = gui::panel ( ui, "sketches", gui::tone::PANEL, made.look.space_small, made.look.space );
	const play::sketches_state& of = sketchbook_of ( made.play, &made.network );

	gui::grow ( ui, box, 1.0f );
	views_sketches_bar ( made, of, narrow );
	gui::grow ( ui, gui::scroller ( ui, "sketches rows" ), 1.0f );
	views_sketches_names ( made, of, narrow );
	views_sketches_drawn ( made, of, narrow );
	gui::end ( ui );
	gui::end ( ui );

}

void workshop::views_sketches_bar ( shell& made, const play::sketches_state& of, bool narrow ) {

	gui::context& ui = made.ui;
	play::sketch_choice choice = of.choice;
	stock::list < stock::text > systems;
	int32_t picked = -1;
	int32_t bar = gui::row ( ui, "sketches bar", made.look.space );

	gui::align ( ui, bar, gui::node_align::CENTER );
	gui::align ( ui, gui::row ( ui, "sketches on", made.look.space, made.look.space_small ), gui::node_align::CENTER );

	if ( gui::check ( ui, "sketches on", !choice.off ) )
		shell_act ( made, choice.off ? "play_sketch on=on" : "play_sketch on=off" );

	gui::label ( ui, "Draw" );
	gui::end ( ui );
	gui::space ( ui, "sketches space", 1.0f );
	systems.push ( stock::text ( "Every system" ) );
	systems.add ( of.systems.data ( ), of.systems.count ( ) );

	int32_t at = ui.nodes.count ( );

	if ( gui::choice ( ui, "sketches system", choice.system.empty ( ) ? systems [ 0 ].get ( ) : choice.system.get ( ), systems, picked ) && picked >= 0 && picked < systems.count ( ) ) {

		choice.system = picked == 0 ? stock::text ( ) : systems [ picked ];
		views_sketches_filter ( made, choice );

	}

	ui.nodes [ at ].want_width = narrow ? SKETCHES_CHOICE_NARROW : SKETCHES_CHOICE;
	gui::tip ( ui, at, "Whose sketches to show" );

	if ( made.network.running ) {

		stock::list < stock::text > sides;

		sides.push ( stock::text ( "Players" ) );
		sides.push ( stock::text ( "Server" ) );
		at = ui.nodes.count ( );

		if ( gui::choice ( ui, "sketches side", sides [ choice.server ? 1 : 0 ].get ( ), sides, picked ) && picked >= 0 && picked < 2 ) {

			choice.server = picked == 1;
			views_sketches_filter ( made, choice );

		}

		ui.nodes [ at ].want_width = SKETCHES_SIDE;
		gui::tip ( ui, at, "Show what each player's own game draws, or what the server draws" );

	}

	at = ui.nodes.count ( );

	if ( gui::selectable ( ui, "Selected only", choice.entity != 0 ) && ( choice.entity != 0 || made.selected != 0 ) ) {

		choice.entity = choice.entity != 0 ? 0 : made.selected;
		views_sketches_filter ( made, choice );

	}

	gui::with_icon ( ui, at, gui::glyph::TARGET, choice.entity != 0 ? gui::tone::ACCENT : gui::tone::TEXT_DIM );
	gui::tip ( ui, at, "Shows only sketches about the entity that is selected now; click again for all" );

	if ( narrow )
		gui::icon_only ( ui, at );

	at = ui.nodes.count ( );

	if ( gui::button ( ui, "Clear the sketches" ) )
		shell_act ( made, "play_sketch_clear" );

	gui::with_icon ( ui, at, gui::glyph::REMOVE, gui::tone::TEXT_DIM );
	gui::icon_only ( ui, at );
	gui::flat ( ui, at );
	gui::tip ( ui, at, shell_tip ( made, "play_sketch_clear" ).get ( ) );
	gui::end ( ui );

}

void workshop::views_sketches_filter ( shell& made, const play::sketch_choice& choice ) {

	action_line line ( "play_sketch_filter" );

	if ( !choice.system.empty ( ) )
		line.text ( "system", choice.system );

	if ( choice.entity != 0 )
		line.text ( "entity", stock::writer ( ).letter ( '@' ).natural ( choice.entity ).take ( ) );

	if ( choice.server )
		line.text ( "side", "server" );

	shell_act ( made, line.take ( ).get ( ) );

}

void workshop::views_sketches_names ( shell& made, const play::sketches_state& of, bool narrow ) {

	gui::context& ui = made.ui;
	stock::list < play::sketch_name > names;
	stock::list < int32_t > counts;
	stock::text turned;
	bool open = !made.sketches_names_folded;

	sketchbook_names ( of, names );
	play::sketches_count ( of, counts );
	counts.resize ( names.count ( ) );

	if ( gui::fold ( ui, "sketches names", "Names", "What is off is neither drawn nor kept", stock::writer ( ).number ( names.count ( ) ).get ( ), open ) )
		made.sketches_names_folded = open;

	for ( int32_t i = 0; open && i < names.count ( ); i++ ) {

		const play::sketch_name& one = names [ i ];
		int32_t row = gui::row ( ui, "sketch name", made.look.space_large, made.look.space_small, i );

		gui::align ( ui, row, gui::node_align::CENTER );
		ui.nodes [ row ].ruled = true;
		ui.nodes [ row ].fill = ui.nodes [ row ].hovered ? gui::tone::CONTROL_HOVER : gui::tone::NONE;
		ui.nodes [ row ].want_height = made.look.control_height;

		if ( gui::check ( ui, "sketch on", one.on ) )
			turned = action_line ( "play_sketch" ).text ( "name", one.name ).text ( "on", one.on ? "off" : "on" ).take ( );

		int32_t name = gui::label_name ( ui, one.name.get ( ), gui::tone::TEXT );

		gui::size ( ui, name, 1.0f, 0.0f );
		gui::grow ( ui, name, 1.0f );
		gui::keep_start ( ui, name );
		ui.nodes [ name ].tinted = one.on && !of.choice.off;
		stock::bytes_copy ( ui.nodes [ name ].color, one.color, sizeof ( one.color ) );
		gui::with_icon ( ui, name, gui::glyph::OUTLINE, gui::tone::TEXT_DIM );
		views_physics_cell ( made, one.on ? stock::writer ( ).number ( counts [ i ] ).get ( ) : "Off", narrow ? SKETCHES_COUNT_NARROW : SKETCHES_LEFT, gui::tone::TEXT_DIM );
		gui::end ( ui );

	}

	if ( open && names.empty ( ) )
		gui::label ( ui, "Nothing yet; a system that takes a lathe::sketch draws in the world", gui::tone::TEXT_DIM );

	if ( !turned.empty ( ) )
		shell_act ( made, turned.get ( ) );

}

void workshop::views_sketches_drawn ( shell& made, const play::sketches_state& of, bool narrow ) {

	gui::context& ui = made.ui;
	stock::list < play::sketch_seen > seen;
	bool open = !made.sketches_drawn_folded;

	play::sketches_shown ( of, seen );

	if ( gui::fold ( ui, "sketches drawn", "Drawn at this tick", "Go back on the timeline to see earlier ones", stock::writer ( ).number ( seen.count ( ) ).get ( ), open ) )
		made.sketches_drawn_folded = open;

	if ( !open )
		return;

	int32_t head = gui::row ( ui, "sketches head", made.look.space_large, made.look.space_small );

	gui::align ( ui, head, gui::node_align::CENTER );
	ui.nodes [ head ].ruled = true;
	ui.nodes [ head ].fill = gui::tone::RAISED;
	ui.nodes [ head ].want_height = made.look.control_height;
	views_physics_cell ( made, "Name", narrow ? SKETCHES_NAME_NARROW : SKETCHES_NAME, gui::tone::TEXT_DIM );

	if ( !narrow )
		views_physics_cell ( made, "System", SKETCHES_SYSTEM, gui::tone::TEXT_DIM );

	views_physics_cell ( made, "Entity", narrow ? SKETCHES_NAME_NARROW : SKETCHES_WHO, gui::tone::TEXT_DIM );
	views_physics_cell ( made, "What", 0.0f, gui::tone::TEXT_DIM );

	if ( !narrow )
		views_physics_cell ( made, "Ticks left", SKETCHES_LEFT, gui::tone::TEXT_DIM );

	gui::end ( ui );

	for ( int32_t i = 0; i < seen.count ( ) && i < SKETCHES_ROWS; i++ )
		views_sketches_row ( made, of, seen [ seen.count ( ) - 1 - i ], narrow, i );

	if ( seen.empty ( ) )
		gui::label ( ui, "None at this tick", gui::tone::TEXT_DIM );
	else if ( seen.count ( ) > SKETCHES_ROWS )
		gui::label ( ui, stock::writer ( ).number ( seen.count ( ) - SKETCHES_ROWS ).add ( " more; filter by a system or the selected entity" ).get ( ), gui::tone::TEXT_DIM );

	if ( of.dropped > 0 )
		gui::label ( ui, stock::writer ( ).number ( of.dropped ).add ( " more were not kept; a tick holds 100,000 at most" ).get ( ), gui::tone::WARNING );

}

void workshop::views_sketches_cell ( shell& made, const char* words, float width, gui::tone ink ) {

	gui::context& ui = made.ui;
	int32_t at = gui::label_name ( ui, words, ink );

	gui::size ( ui, at, width > 0.0f ? width : 1.0f, 0.0f );
	gui::grow ( ui, at, width > 0.0f ? 0.0f : 1.0f );
	gui::keep_start ( ui, at );
	gui::tip ( ui, at, words );

}

void workshop::views_sketches_row ( shell& made, const play::sketches_state& of, const play::sketch_seen& one, bool narrow, int32_t index ) {

	gui::context& ui = made.ui;
	const play::sketch_mark& mark = *one.mark;
	const play::sketch_who* who = mark.who >= 0 ? &of.whos [ mark.who ] : nullptr;
	bool pressed = views_physics_row ( made, "sketch row", index, who && who->id == made.selected && made.selected != 0 );
	stock::writer said;
	stock::writer left;
	float color [ 4 ];

	sketchbook_said ( one, said );
	left.number ( mark.until - of.now );
	play::sketch_looks_color ( of, mark, color );

	int32_t name = gui::label_name ( ui, of.names [ mark.name ].name.get ( ), gui::tone::TEXT );

	gui::size ( ui, name, narrow ? SKETCHES_NAME_NARROW : SKETCHES_NAME, 0.0f );
	gui::keep_start ( ui, name );
	ui.nodes [ name ].tinted = true;
	stock::bytes_copy ( ui.nodes [ name ].color, color, sizeof ( color ) );
	gui::with_icon ( ui, name, views_sketches_glyph ( mark.kind ), gui::tone::TEXT_DIM );

	if ( !narrow )
		views_sketches_cell ( made, of.systems [ mark.system ].get ( ), SKETCHES_SYSTEM, gui::tone::TEXT_DIM );

	views_sketches_cell ( made, who ? who->label.get ( ) : "", narrow ? SKETCHES_NAME_NARROW : SKETCHES_WHO, gui::tone::TEXT );
	views_sketches_cell ( made, said.get ( ), 0.0f, gui::tone::TEXT );

	if ( !narrow )
		views_physics_cell ( made, left.get ( ), SKETCHES_LEFT, gui::tone::TEXT_DIM );

	gui::end ( ui );

	if ( pressed && who )
		choosing_only ( made, who->id );

}

gui::glyph workshop::views_sketches_glyph ( lathe::sketch_kind kind ) {

	const gui::glyph marks [ SKETCHES_KINDS ] = { gui::glyph::DISTANCE, gui::glyph::ONE_WAY, gui::glyph::BOX, gui::glyph::SPHERE, gui::glyph::LETTERS, gui::glyph::CHART };

	return marks [ static_cast < int32_t > ( kind ) % SKETCHES_KINDS ];

}

void workshop::views_sketches_solid ( const shell& made, const double* eye, const float* matrix, graphics::canvas& paint, float x, float y, float width, float height ) {

	play::sketch_sight sight;

	sight.flat = false;
	sight.eye = { eye [ 0 ], eye [ 1 ], eye [ 2 ] };
	sight.font = made.font;
	sight.face = made.ui.face;
	sight.scale = made.look.text / SKETCH_LOOKS_TEXT;
	sight.frame.left = x;
	sight.frame.top = y;
	sight.frame.width = width;
	sight.frame.height = height;
	stock::bytes_copy ( sight.matrix, matrix, sizeof ( sight.matrix ) );
	play::sketch_looks_draw ( made.play.sketches, sight, paint );

}

void workshop::views_sketches_flat ( const shell& made, graphics::canvas& paint, float x, float y, float width, float height ) {

	play::sketch_sight sight;

	sight.font = made.font;
	sight.face = made.ui.face;
	sight.scale = made.look.text / SKETCH_LOOKS_TEXT;
	sight.frame = views_scene_view_frame ( made, x, y, width, height );
	play::sketch_looks_draw ( made.play.sketches, sight, paint );

}