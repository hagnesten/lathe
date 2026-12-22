#include "workshop/views/controls/controls.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/floating/floating.h"
#include "gui/widgets/label/label.h"
#include "gui/paint/paint.h"
#include "play/wiring/wiring.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::views_controls_note ( shell& made, const stock::text& problem, bool failed ) {

	gui::context& ui = made.ui;
	int32_t note = gui::row ( ui, "controls problem", 0.0f );
	const gui::node* before = gui::nodes_before ( ui, ui.nodes [ note ].id );
	const float inset = PAINT_ARROW + made.look.space_small;

	ui.nodes [ note ].inset = inset;
	gui::label ( ui, gui::floating_wrap ( ui, problem, stock::max ( CONTROLS_NOTE_LEAST, before ? before->width - inset * 2.0f : 0.0f ) ).get ( ), failed ? gui::tone::DANGER : gui::tone::WARNING );
	gui::end ( ui );

}

void workshop::views_controls_row ( shell& made, const world::world& in, world::entity one, const char* type, value_row& row, inspector_keying& keying, stock::text& pending ) {

	if ( keying.shown ) {

		stock::list < stock::text > parts;

		row.field = stock::writer ( ).add ( type ).letter ( '.' ).add ( row.name ).take ( );
		parts.push ( row.field );
		row.keyed = views_inspector_keyed ( made, in, one, keying, parts );

	}

	views_parameters_row ( made, row, pending );

}

void workshop::views_controls ( shell& made, const world::world& in, world::entity one, inspector_keying& keying, stock::text& pending ) {

	const animation::shelf_wiring* rig = play::wiring_of ( in, one );
	bool many = made.chosen.count ( ) > 1;
	bool any = rig && !rig->failed && !rig->made.controls.empty ( );
	lathe::rig_3d kept;
	float values [ WIRING_CONTROLS_MOST ];

	if ( !world::cells_read ( in, one, in.types.rig_3d, kept ) )
		return;

	if ( !many && rig && !rig->problem.empty ( ) )
		views_controls_note ( made, rig->problem, rig->failed );

	if ( many || !rig || !rig->failed )
		views_parameters_title ( made, many ? "Select one character to see its controls" : !rig ? "Pick a rig to see its controls" : any ? "Controls" : "The rig has no controls" );

	if ( many || !any )
		return;

	play::wiring_controls ( rig->made, kept, values );

	for ( int32_t c = 0; c < rig->made.controls.count ( ); c++ ) {

		const animation::wiring_control& control = rig->made.controls [ c ];
		value_row row;

		row.name = control.name;
		row.value = values [ c ];
		row.own = kept.find ( control.key ) >= 0;
		row.index = c;
		row.action = "rig_set";
		row.reset = "Leave it at what the rig starts it with";
		views_controls_row ( made, in, one, "rig_3d", row, keying, pending );

	}

}