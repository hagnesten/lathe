#include "gui/game/narrating/narrating.h"
#include "stock/strings/writer/writer.h"

bool gui::narrating_role ( lathe::ui_kind kind, narrated_role& out ) {

	switch ( kind ) {

		case lathe::ui_kind::SCREEN:
		case lathe::ui_kind::PANEL:
			out = narrated_role::GROUP;
			return true;

		case lathe::ui_kind::LABEL:
		case lathe::ui_kind::RICH:
			out = narrated_role::WORDS;
			return true;

		case lathe::ui_kind::BUTTON:
		case lathe::ui_kind::THUMB_BUTTON:
			out = narrated_role::BUTTON;
			return true;

		case lathe::ui_kind::CHECK:
			out = narrated_role::CHECK;
			return true;

		case lathe::ui_kind::SLIDER:
			out = narrated_role::SLIDER;
			return true;

		case lathe::ui_kind::FIELD:
			out = narrated_role::FIELD;
			return true;

		case lathe::ui_kind::PICTURE:
			out = narrated_role::PICTURE;
			return true;

		case lathe::ui_kind::PROGRESS:
			out = narrated_role::PROGRESS;
			return true;

		case lathe::ui_kind::CONTROL:
			out = narrated_role::CONTROL;
			return true;

		default:
			return false;

	}

}

void gui::narrating_tree ( const stage& on, stock::list < narrated >& out ) {

	stock::list < int32_t > holders;

	out.clear ( );

	for ( const stage_trace& one : on.traces ) {

		narrated made;

		while ( holders.count ( ) > one.depth )
			holders.pop ( );

		int32_t parent = holders.empty ( ) ? NARRATING_NONE : holders.back ( );
		bool kept = one.node >= 0 && one.node < on.ui.nodes.count ( ) && narrating_role ( one.kind, made.role );

		holders.push ( kept ? out.count ( ) : parent );

		if ( !kept )
			continue;

		made.parent = parent;
		narrating_fill ( on, one, made );
		out.push ( stock::move ( made ) );

	}

}

void gui::narrating_fill ( const stage& on, const stage_trace& from, narrated& out ) {

	const node& one = on.ui.nodes [ from.node ];

	out.id = one.id;
	out.x = one.x;
	out.y = one.y;
	out.width = one.width;
	out.height = one.height;
	out.disabled = one.disabled;
	out.focused = one.focused || one.navigated;
	out.name = from.kind == lathe::ui_kind::PICTURE || from.words.empty ( ) ? from.key : from.words;

	if ( out.role == narrated_role::FIELD )
		out.value = one.words;

	if ( out.role == narrated_role::SLIDER || out.role == narrated_role::PROGRESS ) {

		out.amount = one.amount;
		out.value = stock::writer ( ).fixed ( static_cast < double > ( one.amount ) * 100.0, 0 ).add ( " percent" ).take ( );

	}

	if ( out.role == narrated_role::CHECK && one.first != NODES_NONE ) {

		const node& box = on.ui.nodes [ one.first ];

		out.on = box.selected;
		out.focused = out.focused || box.focused || box.navigated;
		out.disabled = out.disabled || box.disabled;
		out.value = stock::text ( box.selected ? "on" : "off" );

	}

}

int32_t gui::narrating_focus ( const stock::list < narrated >& tree ) {

	for ( int32_t i = 0; i < tree.count ( ); i++ )
		if ( tree [ i ].focused )
			return i;

	return NARRATING_NONE;

}

stock::text gui::narrating_line ( const narrated& one ) {

	const char* const names [ NARRATING_ROLES ] = { "", "", "button", "check box", "slider", "text field", "picture", "progress", "control" };
	const char* role = names [ static_cast < int32_t > ( one.role ) ];
	stock::writer out;

	out.add ( one.name );

	if ( role [ 0 ] )
		out.add ( out.empty ( ) ? "" : ", " ).add ( role );

	if ( !one.value.empty ( ) )
		out.add ( ", " ).add ( one.value );

	if ( one.disabled )
		out.add ( ", not available" );

	return out.take ( );

}