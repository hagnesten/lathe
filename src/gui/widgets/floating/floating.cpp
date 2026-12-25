#include "gui/widgets/floating/floating.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "gui/widgets/menu/menu.h"
#include "gui/layout/layout.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void gui::tip ( context& ui, int32_t at, const char* words ) {

	if ( at >= 0 && at < ui.nodes.count ( ) )
		ui.nodes [ at ].tip = stock::text ( words ? words : "" );

}

bool gui::drawer ( context& ui, const char* key, const char* shown, bool open, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::CHOICE, key, index );

	ui.nodes [ at ].words = stock::text ( shown );
	ui.nodes [ at ].padding = ui.look ? ui.look->space : 8.0f;
	ui.nodes [ at ].want_height = ui.look ? ui.look->control_height : 28.0f;
	ui.nodes [ at ].selected = open;

	return nodes_press ( ui, at );

}

bool gui::choice ( context& ui, const char* key, const char* shown, const stock::list < stock::text >& options, int32_t& picked, int32_t index ) {

	int32_t at = nodes_add ( ui, node_kind::CHOICE, key, index );
	bool started = ui.pointer.down && !ui.was_down;
	bool hovered = ui.nodes [ at ].hovered;
	uint64_t id = ui.nodes [ at ].id;
	bool result = false;

	ui.nodes [ at ].words = stock::text ( shown ? shown : "" );
	ui.nodes [ at ].padding = ui.look ? ui.look->space : 8.0f;
	ui.nodes [ at ].want_height = ui.look ? ui.look->control_height : 28.0f;
	ui.nodes [ at ].selected = ui.popup_id == id;
	nodes_press ( ui, at );

	if ( ui.popup_done == id ) {

		picked = ui.popup_pick;
		ui.popup_done = 0;
		result = picked >= 0;

	}

	if ( started && hovered ) {

		const node* before = nodes_before ( ui, id );

		if ( ui.popup_id == id || !before ) {

			ui.popup_id = 0;

		} else {

			ui.popup_id = id;
			ui.popup_box [ 0 ] = before->x;
			ui.popup_box [ 1 ] = before->y;
			ui.popup_box [ 2 ] = before->width;
			ui.popup_box [ 3 ] = before->height;
			ui.popup_options = options;

		}

	}

	return result;

}

void gui::floating ( context& ui ) {

	floating_popup ( ui );
	floating_tip ( ui );

}

void gui::floating_popup ( context& ui ) {

	bool started = ui.pointer.down && !ui.was_down;

	if ( ui.popup_id == 0 )
		return;

	bool on_choice = input_hits ( ui.pointer, ui.popup_box [ 0 ], ui.popup_box [ 1 ], ui.popup_box [ 2 ], ui.popup_box [ 3 ] );

	if ( ui.keys.escape || ( started && !on_choice && !nodes_over_block ( ui ) ) ) {

		ui.popup_id = 0;

		return;

	}

	float gap = ui.look ? ui.look->space_small : 4.0f;
	float tall = static_cast < float > ( ui.popup_options.count ( ) ) * ( ui.look ? ui.look->control_height : 28.0f ) + gap * 2.0f;
	float below = ui.popup_box [ 1 ] + ui.popup_box [ 3 ] + gap;
	block room = nodes_area ( ui, ui.popup_box [ 0 ], ui.popup_box [ 1 ] );
	float y = below + tall > room.y + room.height ? stock::max ( room.y, ui.popup_box [ 1 ] - gap - tall ) : below;
	float width = stock::max ( FLOATING_LEAST_WIDTH, ui.popup_box [ 2 ] );
	float x = stock::max ( room.x, stock::min ( ui.popup_box [ 0 ], room.x + room.width - width ) );
	int32_t drop = overlay ( ui, "popup", x, y, 0.0f, 0.0f, tone::RAISED );
	uint64_t owner = ui.popup_id;

	ui.nodes [ drop ].padding = gap;
	blocking ( ui, drop );
	size ( ui, column ( ui, "least" ), width - gap * 2.0f, 0.0f );
	end ( ui );

	for ( int32_t i = 0; i < ui.popup_options.count ( ); i++ ) {

		if ( !menu_item ( ui, ui.popup_options [ i ].get ( ), ui.popup_options [ i ].get ( ), "", true, i ) )
			continue;

		ui.popup_done = owner;
		ui.popup_pick = i;
		ui.popup_id = 0;

	}

	end ( ui );

}

void gui::floating_tip ( context& ui ) {

	if ( ui.tip_id == 0 || ui.popup_id != 0 || ui.pointer.time - ui.tip_since < FLOATING_TIP_DELAY )
		return;

	float pad = ui.look ? ui.look->space_small : 4.0f;
	float size = ui.look ? ui.look->text : 16.0f;
	stock::text lines = floating_wrap ( ui, ui.tip_words, FLOATING_TIP_WIDTH );
	float width = 0.0f;
	float tall = 0.0f;

	layout_text ( ui, lines.get ( ), size, width, tall );

	block room = nodes_area ( ui, ui.pointer.x, ui.pointer.y );
	float x = stock::max ( room.x + pad, stock::min ( ui.tip_x, room.x + room.width - width - pad * 4.0f ) );
	float y = ui.tip_y + FLOATING_TIP_GAP;

	if ( y + tall + pad * 2.0f > room.y + room.height )
		y = stock::max ( room.y, room.y + room.height - tall - pad * 3.0f );

	int32_t box = overlay ( ui, "tip", stock::round ( x ), stock::round ( y ), 0.0f, 0.0f, tone::RAISED );

	ui.nodes [ box ].padding = pad;
	ui.nodes [ box ].inset = pad;
	ui.nodes [ box ].outlined = true;
	label ( ui, lines.get ( ), tone::TEXT );
	end ( ui );

}

stock::text gui::floating_wrap ( const context& ui, const stock::text& words, float most ) {

	float size = ui.look ? ui.look->text : 16.0f;
	stock::writer out;
	stock::writer line;
	int32_t from = 0;

	for ( int32_t i = 0; i <= words.size ( ); i++ ) {

		if ( i < words.size ( ) && words [ i ] != ' ' )
			continue;

		stock::text word = words.part ( from, i - from );
		stock::writer tried;
		float width = 0.0f;
		float tall = 0.0f;

		tried.add ( line.get ( ) );

		if ( !line.empty ( ) )
			tried.letter ( ' ' );

		tried.add ( word );
		layout_text ( ui, tried.get ( ), size, width, tall );

		if ( width > most && !line.empty ( ) ) {

			if ( !out.empty ( ) )
				out.letter ( '\n' );

			out.add ( line.get ( ) );
			line.clear ( );
			line.add ( word );

		} else {

			line.clear ( );
			line.add ( tried.get ( ) );

		}

		from = i + 1;

	}

	if ( !line.empty ( ) ) {

		if ( !out.empty ( ) )
			out.letter ( '\n' );

		out.add ( line.get ( ) );

	}

	return stock::text ( out.get ( ), out.size ( ) );

}