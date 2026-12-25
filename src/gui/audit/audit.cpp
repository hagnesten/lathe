#include "gui/audit/audit.h"
#include "gui/layout/layout.h"
#include "gui/widgets/icon/icon.h"
#include "stock/math/scalar/scalar.h"

void gui::audit_run ( const context& ui, stock::list < audit_note >& out ) {

	out.clear ( );

	for ( int32_t at = 0; at < ui.nodes.count ( ); at++ ) {

		const node& one = ui.nodes [ at ];
		audit_note note;

		note.node = at;
		note.words = audit_words ( ui, at );

		if ( audit_cut ( ui, one, note.wanted, note.room ) ) {

			note.kind = AUDIT_CUT;
			out.push ( note );

		}

		bool control = one.kind == node_kind::FIELD || one.kind == node_kind::BUTTON || one.kind == node_kind::SELECTABLE || one.kind == node_kind::TAB || one.kind == node_kind::MENU_ITEM || one.kind == node_kind::CHOICE;
		float least = ( ui.look ? ui.look->control_height : 28.0f ) * AUDIT_LEAST_HEIGHT;

		if ( control && one.height > 0.0f && one.height < least ) {

			note.kind = AUDIT_SQUASHED;
			note.wanted = least;
			note.room = one.height;
			out.push ( note );

		}

		block room = nodes_area ( ui, one.x + one.width * 0.5f, one.y + one.height * 0.5f );

		if ( one.width > 0.0f && one.height > 0.0f && ( one.x < room.x - AUDIT_SLACK || one.y < room.y - AUDIT_SLACK || one.x + one.width > room.x + room.width + AUDIT_SLACK || one.y + one.height > room.y + room.height + AUDIT_SLACK ) && one.clip_x <= -NODES_FAR + 1.0f ) {

			note.kind = AUDIT_OUTSIDE;
			out.push ( note );

		}

		if ( one.parent == NODES_NONE || one.placed )
			continue;

		const node& holder = ui.nodes [ one.parent ];

		if ( !holder.scrolls && !holder.wraps && one.width > 0.0f && one.height > 0.0f && ( one.x < holder.x - AUDIT_SLACK || one.y < holder.y - AUDIT_SLACK || one.x + one.width > holder.x + holder.width + AUDIT_SLACK || one.y + one.height > holder.y + holder.height + AUDIT_SLACK ) ) {

			note.kind = AUDIT_SPILL;
			note.other = one.parent;
			out.push ( note );

		}

		for ( int32_t next = one.next; next != NODES_NONE; next = ui.nodes [ next ].next ) {

			const node& other = ui.nodes [ next ];

			if ( other.placed || !audit_meets ( one, other ) )
				continue;

			note.kind = AUDIT_OVERLAP;
			note.other = next;
			out.push ( note );

		}

	}

}

bool gui::audit_cut ( const context& ui, const node& one, float& wanted, float& room ) {

	bool worded = one.kind == node_kind::TEXT || one.kind == node_kind::BUTTON || one.kind == node_kind::SELECTABLE || one.kind == node_kind::MENU_ITEM;

	if ( !worded || one.words.empty ( ) || one.icon_only || one.cut_start || one.cut_middle || one.cut_end || one.shrink > 0.0f || one.words.find ( "\n" ) >= 0 || !ui.font )
		return false;

	float tall = 0.0f;

	layout_text ( ui, one.words.get ( ), one.text_size, wanted, tall );
	room = one.width - ( one.padding + one.inset ) * 2.0f - ( one.iconic ? ICON_SIZE + ICON_GAP : 0.0f );

	return wanted > room + AUDIT_SLACK;

}

bool gui::audit_meets ( const node& one, const node& other ) {

	if ( one.width <= 0.0f || one.height <= 0.0f || other.width <= 0.0f || other.height <= 0.0f )
		return false;

	float across = stock::min ( one.x + one.width, other.x + other.width ) - stock::max ( one.x, other.x );
	float down = stock::min ( one.y + one.height, other.y + other.height ) - stock::max ( one.y, other.y );

	return across > AUDIT_SLACK && down > AUDIT_SLACK;

}

stock::text gui::audit_words ( const context& ui, int32_t at ) {

	for ( int32_t look = at; look != NODES_NONE; look = ui.nodes [ look ].parent ) {

		if ( !ui.nodes [ look ].words.empty ( ) )
			return ui.nodes [ look ].words;

		int32_t child = ui.nodes [ look ].first;

		while ( child != NODES_NONE && ui.nodes [ child ].words.empty ( ) )
			child = ui.nodes [ child ].next;

		if ( child != NODES_NONE )
			return stock::text ( stock::writer ( ).add ( "near " ).add ( ui.nodes [ child ].words ).get ( ) );

	}

	return stock::text ( );

}

void gui::audit_write ( const context& ui, const audit_note& note, stock::writer& out ) {

	const char* kinds [ AUDIT_KINDS ] = { "cut", "overlap", "spill", "outside", "squashed" };
	const node& one = ui.nodes [ note.node ];

	out.add ( kinds [ note.kind ] ).add ( ": \"" ).add ( note.words ).add ( "\" at " ).number ( static_cast < int64_t > ( one.x ) ).letter ( ',' ).number ( static_cast < int64_t > ( one.y ) ).letter ( ' ' ).number ( static_cast < int64_t > ( one.width ) ).letter ( 'x' ).number ( static_cast < int64_t > ( one.height ) );

	if ( note.kind == AUDIT_CUT )
		out.add ( ", " ).number ( static_cast < int64_t > ( note.wanted ) ).add ( " px of text in " ).number ( static_cast < int64_t > ( note.room ) );

	if ( note.other >= 0 && note.kind == AUDIT_OVERLAP )
		out.add ( ", over \"" ).add ( audit_words ( ui, note.other ) ).letter ( '"' );

	if ( note.other >= 0 && note.kind == AUDIT_SPILL )
		out.add ( ", out of \"" ).add ( audit_words ( ui, note.other ) ).letter ( '"' );

}