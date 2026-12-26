#include "gui/game/prompting/prompting.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/icon/icon.h"
#include "gui/widgets/label/label.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

int32_t gui::prompting_found ( stage& on, const char* action, input::binding* out, bool& pad ) {

	int32_t which = on.desk ? input::actions_find ( *on.desk->map, action ) : ACTIONS_NONE;

	if ( which == ACTIONS_NONE || on.desk->used == input::remap_device::TOUCH )
		return 0;

	pad = on.desk->used == input::remap_device::PAD;

	for ( int32_t turn = 0; turn < 2; turn++ ) {

		stock::list < input::remap_slot > slots;
		int32_t count = 0;

		input::remapping_slots ( on.desk->map->actions [ which ], which, pad, slots );

		for ( const input::remap_slot& slot : slots )
			if ( count < PROMPTING_PARTS && slot.bound != ACTIONS_NONE && slot.bound == slots [ 0 ].bound && input::remapping_at ( *on.desk->map, slot, out [ count ] ) )
				count++;

		if ( count > 0 )
			return count;

		pad = !pad;

	}

	return 0;

}

stock::text gui::prompting_name ( const input::binding& bound ) {

	stock::text name;
	stock::writer out;

	if ( bound.source == input::bind_source::KEY )
		name = stock::text ( os::key_name ( static_cast < os::key > ( bound.codes [ 0 ] ) ) );
	else if ( bound.source == input::bind_source::MOUSE )
		name = stock::text ( stock::writer ( ).add ( "mouse_" ).add ( input::devices_mouse_name ( static_cast < os::mouse_button > ( bound.codes [ 0 ] ) ) ).get ( ) );
	else if ( bound.source == input::bind_source::PAD_BUTTON )
		name = stock::text ( os::pad_button_name ( static_cast < os::pad_button > ( bound.codes [ 0 ] ) ) );
	else if ( bound.source == input::bind_source::PAD_STICK )
		name = stock::text ( bound.codes [ 0 ] == static_cast < int32_t > ( os::pad_axis::LEFT_X ) ? "left_stick_move" : "right_stick_move" );
	else if ( bound.source == input::bind_source::PAD_AXIS )
		name = stock::text ( os::pad_axis_name ( static_cast < os::pad_axis > ( bound.codes [ 0 ] ) ) );

	for ( int32_t i = 0; i < name.size ( ); i++ ) {

		char letter = name [ i ];
		bool plain = ( letter >= 'a' && letter <= 'z' ) || ( letter >= '0' && letter <= '9' ) || letter == '_';

		if ( letter >= 'A' && letter <= 'Z' )
			out.letter ( static_cast < char > ( letter + 32 ) );
		else if ( plain || letter == ' ' )
			out.letter ( plain ? letter : '_' );
		else
			out.add ( "code_" ).number ( static_cast < int32_t > ( static_cast < uint8_t > ( letter ) ) );

	}

	return out.take ( );

}

const char* gui::prompting_folder ( const stage& on, bool pad ) {

	os::pad_family family = on.desk ? on.desk->family : os::pad_family::GENERIC;

	if ( !pad )
		return "keys";

	if ( family == os::pad_family::DUALSHOCK || family == os::pad_family::DUALSENSE )
		return "playstation";

	if ( family == os::pad_family::SWITCH_PRO || family == os::pad_family::JOYCON_LEFT || family == os::pad_family::JOYCON_RIGHT )
		return "nintendo";

	return "xbox";

}

bool gui::prompting_picture ( stage& on, const input::binding& bound, bool pad, stock::text& out ) {

	const stock::text& folder = on.styled.steer.prompts;

	if ( folder.empty ( ) || bound.chorded )
		return false;

	out = stock::writer ( ).add ( folder ).letter ( '/' ).add ( prompting_folder ( on, pad ) ).letter ( '/' ).add ( prompting_name ( bound ) ).add ( ".png" ).take ( );

	for ( const stage_picture& one : on.prompted )
		if ( one.path == out )
			return one.found;

	stage_picture made;

	made.path = out;
	made.found = os::file_exists ( stock::path_join ( on.sheet_root, out ) );
	on.prompted.push ( made );

	return made.found;

}

stock::text gui::prompting_words ( stage& on, const char* action ) {

	input::binding found [ PROMPTING_PARTS ];
	stock::writer out;
	bool pad = false;
	int32_t count = prompting_found ( on, action, found, pad );

	for ( int32_t i = 0; i < count; i++ )
		out.add ( i ? " " : "" ).add ( input::remapping_words ( found [ i ], on.desk->family ) );

	return out.take ( );

}

int32_t gui::prompting_make ( stage& on, const lathe::ui_item& item, const char* action ) {

	context& ui = on.ui;
	input::binding found [ PROMPTING_PARTS ];
	bool pad = false;
	int32_t count = prompting_found ( on, action, found, pad );
	int32_t skin = skin_find ( on.styled.skins, "prompt" );
	float side = item.width > 0.0f ? stage_length ( on, item.width ) : on.scaled.control_height;

	if ( count == 0 )
		return NODES_NONE;

	int32_t at = row ( ui, action, on.scaled.space_small, 0.0f, item.index );

	ui.nodes [ at ].align = node_align::CENTER;

	for ( int32_t i = 0; i < count; i++ ) {

		stock::text path;

		if ( prompting_picture ( on, found [ i ], pad, path ) ) {

			int32_t shown = picture ( ui, "picture", path.get ( ), 0.0f, tone::TEXT, i );

			ui.nodes [ shown ].rooted = true;
			ui.nodes [ shown ].want_width = side;
			ui.nodes [ shown ].want_height = side;

			continue;

		}

		int32_t box = panel ( ui, "key", tone::CONTROL, 0.0f, on.scaled.space_small, i );

		ui.nodes [ box ].inset = on.scaled.space;
		ui.nodes [ box ].outlined = true;
		stage_dress ( on, box, skin );

		int32_t said = label ( ui, "words", tone::TEXT );

		ui.nodes [ said ].words = input::remapping_words ( found [ i ], on.desk->family );
		stage_dress ( on, said, skin_find ( on.styled.skins, "label" ) );
		end ( ui );

	}

	end ( ui );

	return at;

}

const char* gui::prompting_say ( stage& on, const char* action, int32_t* device ) {

	if ( device )
		*device = on.desk ? static_cast < int32_t > ( on.desk->used ) : 0;

	on.said.push ( action ? prompting_words ( on, action ) : stock::text ( ) );

	return on.said.back ( ).get ( );

}

const char* gui::prompting_output ( void* given, const char* action, int32_t* device ) {

	return given ? prompting_say ( *static_cast < stage* > ( given ), action, device ) : "";

}