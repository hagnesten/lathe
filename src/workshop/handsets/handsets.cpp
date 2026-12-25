#include "workshop/handsets/handsets.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::handset workshop::handsets_known [ HANDSETS ] = {
	{ .name = "none", .title = "No device" },
	{ .name = "phone", .title = "Phone, upright", .width = 1080, .height = 2340, .density = 4.2f, .insets = { 0.0f, 110.0f, 0.0f, 70.0f }, .touch = true, .hole = true, .tier = 1 },
	{ .name = "phone_wide", .title = "Phone, sideways", .width = 2340, .height = 1080, .density = 4.2f, .insets = { 110.0f, 0.0f, 110.0f, 60.0f }, .touch = true, .hole = true, .tier = 1 },
	{ .name = "small_phone", .title = "Small phone", .width = 720, .height = 1280, .density = 3.1f, .insets = { 0.0f, 48.0f, 0.0f, 0.0f }, .touch = true, .tier = 0 },
	{ .name = "tablet", .title = "Tablet", .width = 2048, .height = 1536, .density = 2.75f, .insets = { 0.0f, 40.0f, 0.0f, 40.0f }, .touch = true, .tier = 1 },
	{ .name = "handheld", .title = "Handheld", .width = 1280, .height = 800, .density = 2.2f, .touch = true, .tier = 1 },
	{ .name = "laptop", .title = "Laptop", .width = 1920, .height = 1200, .density = 1.5f, .tier = 1 },
	{ .name = "television", .title = "Television", .width = 3840, .height = 2160, .density = 2.0f, .insets = { 192.0f, 108.0f, 192.0f, 108.0f }, .tier = 2 }
};

void workshop::handsets_register ( action_registry& registry ) {

	const stock::text devices = actions_choices ( HANDSETS, handsets_name );
	const stock::text tiers = actions_choices ( HANDSETS_TIERS, handsets_tier_name );
	const action_row rows [ ] = {
		{
			.name = "game_device",
			.title = "Preview device",
			.shape = gui::glyph::GAME,
			.description = "Shows the Game view as a device would: its screen in pixels, the edges its corners and camera take from the safe area, the mouse as a finger, and its quality tier. Choosing a device sets touch and quality to what it has; either can be given to change it.",
			.menu = "Play/Preview/Preview device",
			.keywords = "device simulator phone tablet handheld television screen safe area notch touch finger quality mobile preview",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = handsets_use,
			.arguments = {
				{ .name = "device", .kind = argument_kind::CHOICE, .tip = "The device; left out, the one shown stays", .choices = devices.get ( ) },
				{ .name = "touch", .kind = argument_kind::CHOICE, .tip = "Whether the left mouse button is a finger on the screen", .choices = "on off" },
				{ .name = "quality", .kind = argument_kind::CHOICE, .tip = "The quality tier the game is drawn at; scene keeps the scene's own", .choices = tiers.get ( ) }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::handsets_use ( action_context& at, const action_values& given, action_result& out ) {

	stock::text device ( given.get ( "device" ) );
	stock::text touch ( given.get ( "touch" ) );
	stock::text quality ( given.get ( "quality" ) );
	handset_state& kept = *at.handset;

	for ( int32_t i = 0; i < HANDSETS; i++ ) {

		if ( !( device == handsets_known [ i ].name ) )
			continue;

		kept.device = i;
		kept.touch = handsets_known [ i ].touch;
		kept.tier = handsets_known [ i ].tier;

	}

	if ( !touch.empty ( ) )
		kept.touch = touch == "on";

	for ( int32_t i = 0; i < HANDSETS_TIERS; i++ )
		if ( quality == handsets_tier_name ( i ) )
			kept.tier = i;

	const handset& shown = handsets_of ( kept );
	stock::writer said;

	said.add ( "the Game view shows " );

	if ( shown.width > 0 )
		said.add ( shown.title ).add ( ", " ).number ( shown.width ).add ( " \xC3\x97 " ).number ( shown.height );
	else
		said.add ( "no device" );

	said.add ( kept.touch ? ", touch on" : ", touch off" ).add ( ", quality " ).add ( handsets_tier_name ( kept.tier ) );
	out.message = said.take ( );

	return true;

}

const workshop::handset& workshop::handsets_of ( const handset_state& of ) {

	return handsets_known [ of.device >= 0 && of.device < HANDSETS ? of.device : HANDSETS_NONE ];

}

const char* workshop::handsets_name ( int32_t index ) {

	return handsets_known [ index >= 0 && index < HANDSETS ? index : HANDSETS_NONE ].name;

}

const char* workshop::handsets_tier_name ( int32_t index ) {

	const char* names [ HANDSETS_TIERS ] = { "low", "medium", "high", "scene" };

	return names [ index >= 0 && index < HANDSETS_TIERS ? index : HANDSETS_TIER_OWN ];

}

const char* workshop::handsets_tier_title ( int32_t index ) {

	const char* titles [ HANDSETS_TIERS ] = { "Low quality", "Medium quality", "High quality", "Scene quality" };

	return titles [ index >= 0 && index < HANDSETS_TIERS ? index : HANDSETS_TIER_OWN ];

}

int32_t workshop::handsets_quality ( const handset_state& of ) {

	return of.tier >= 0 && of.tier < HANDSETS_TIER_OWN ? of.tier : -1;

}

void workshop::handsets_fit ( const handset& one, float x, float y, float width, float height, float* out ) {

	float across = static_cast < float > ( one.width );
	float down = static_cast < float > ( one.height );
	float body = stock::min ( across, down ) * HANDSETS_BODY;
	float room_across = stock::max ( 1.0f, width - HANDSETS_MARGIN * 2.0f );
	float room_down = stock::max ( 1.0f, height - HANDSETS_MARGIN * 2.0f );
	float scale = stock::min ( room_across / ( across + body * 2.0f ), room_down / ( down + body * 2.0f ) );

	out [ 2 ] = stock::max ( 1.0f, stock::round ( across * scale ) );
	out [ 3 ] = stock::max ( 1.0f, stock::round ( down * scale ) );
	out [ 0 ] = stock::round ( x + ( width - out [ 2 ] ) * 0.5f );
	out [ 1 ] = stock::round ( y + ( height - out [ 3 ] ) * 0.5f );

}

void workshop::handsets_body ( const handset& one, graphics::canvas& paint, const float* fit ) {

	const float edge [ 4 ] = { 0.30f, 0.31f, 0.33f, 1.0f };
	const float body [ 4 ] = { 0.06f, 0.06f, 0.07f, 1.0f };
	float side = stock::min ( fit [ 2 ], fit [ 3 ] );
	float rim = stock::max ( 2.0f, stock::floor ( side * HANDSETS_BODY ) );
	float round = side * ( one.touch ? HANDSETS_ROUND : HANDSETS_BODY );

	graphics::canvas_rounded ( paint, fit [ 0 ] - rim, fit [ 1 ] - rim, fit [ 2 ] + rim * 2.0f, fit [ 3 ] + rim * 2.0f, round, edge );
	graphics::canvas_rounded ( paint, fit [ 0 ] - rim + 1.0f, fit [ 1 ] - rim + 1.0f, fit [ 2 ] + rim * 2.0f - 2.0f, fit [ 3 ] + rim * 2.0f - 2.0f, round - 1.0f, body );

}

void workshop::handsets_hole ( const handset& one, graphics::canvas& paint, const float* fit ) {

	const float black [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	if ( !one.hole )
		return;

	bool upright = one.height > one.width;
	float scale = fit [ 2 ] / static_cast < float > ( one.width );
	float inset = ( upright ? one.insets [ 1 ] : one.insets [ 0 ] ) * scale;
	float deep = stock::round ( inset * HANDSETS_HOLE_DEEP );
	float wide = stock::round ( ( upright ? fit [ 2 ] : fit [ 3 ] ) * HANDSETS_HOLE_WIDE );
	float away = stock::round ( ( inset - deep ) * 0.5f );

	if ( upright )
		graphics::canvas_rounded ( paint, stock::round ( fit [ 0 ] + ( fit [ 2 ] - wide ) * 0.5f ), fit [ 1 ] + away, wide, deep, deep * 0.5f, black );
	else
		graphics::canvas_rounded ( paint, fit [ 0 ] + away, stock::round ( fit [ 1 ] + ( fit [ 3 ] - wide ) * 0.5f ), deep, wide, deep * 0.5f, black );

}

bool workshop::handsets_finger ( handset_state& of, os::event& got ) {

	bool pressed = got.kind == os::event_kind::MOUSE_DOWN && got.button == os::mouse_button::LEFT;
	bool released = got.kind == os::event_kind::MOUSE_UP && got.button == os::mouse_button::LEFT;
	bool moved = got.kind == os::event_kind::MOUSE_MOVED;
	bool starts = pressed && of.touch;

	if ( !starts && !( of.pressing && ( released || moved ) ) )
		return false;

	got.touch = os::contact ( );
	got.touch.id = HANDSETS_FINGER;
	got.touch.down = !released;
	got.touch.pressure = released ? 0.0f : 1.0f;
	got.touch.x = static_cast < float > ( got.x );
	got.touch.y = static_cast < float > ( got.y );
	got.kind = starts ? os::event_kind::CONTACT_DOWN : released ? os::event_kind::CONTACT_UP : os::event_kind::CONTACT_MOVED;
	of.pressing = !released;

	return true;

}