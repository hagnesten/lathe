#include "workshop/display/display.h"
#include "gpu/surfaces/surfaces.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"

void workshop::display_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;
	action_argument range = actions_argument ( "range", argument_kind::CHOICE, "off draws plain 8-bit sRGB, hdr10 10-bit PQ in BT.2020, scrgb 16-bit floating point", true, nullptr );

	for ( int32_t i = 0; i < DISPLAY_RANGES; i++ )
		range.choices.push ( stock::text ( gpu::color_range_name ( static_cast < gpu::color_range > ( i ) ) ) );

	made.journaled = false;
	made.needs = ACTION_NEEDS_WINDOW;
	made.arguments.push ( range );
	made.name = stock::text ( "display_hdr" );
	made.title = stock::text ( "HDR" );
	made.description = stock::text ( "Draws the editor's window in HDR on a display that has HDR turned on in Windows: hdr10 as 10-bit PQ in BT.2020, scrgb as 16-bit floating point linear light. The interface keeps the brightness Windows gives SDR content, and a display without HDR keeps plain 8-bit sRGB." );
	made.menu = stock::text ( "Window/HDR" );
	made.keywords = stock::text ( "hdr high dynamic range hdr10 pq scrgb display monitor nits brightness" );
	made.run = display_hdr;
	actions_register ( registry, made, why );

}

bool workshop::display_hdr ( action_context& at, const action_values& given, action_result& out ) {

	const char* range = given.get ( "range" );
	gpu::color_range picked = gpu::color_range::STANDARD;

	if ( !at.hdr_range || !range || !gpu::color_range_parse ( range, picked ) ) {

		out.message = stock::text ( at.hdr_range ? "HDR is off, hdr10 or scrgb" : "there is no editor window here" );

		return false;

	}

	*at.hdr_range = static_cast < int32_t > ( picked );
	out.message = stock::text ( picked == gpu::color_range::STANDARD ? "drawing in plain 8-bit sRGB" : picked == gpu::color_range::HDR10 ? "drawing in HDR10 where the display has HDR on" : "drawing in scRGB where the display has HDR on" );

	return true;

}

const char* workshop::display_range_word ( int32_t range ) {

	const char* words [ DISPLAY_RANGES ] = { "Off", "HDR10", "scRGB" };

	return words [ stock::clamp ( range, 0, DISPLAY_RANGES - 1 ) ];

}

stock::text workshop::display_hdr_said ( const os::monitor_hdr& facts, bool known, int32_t wanted, int32_t shown ) {

	stock::writer said;

	if ( !known )
		return stock::text ( "For a display with HDR on in Windows" );

	if ( !facts.supported && !facts.enabled )
		said.add ( "This monitor has no HDR" );
	else if ( !facts.enabled )
		said.add ( "Off in Windows for this monitor" );
	else if ( wanted != 0 && shown == 0 )
		said.add ( "No HDR format from the graphics card" );
	else
		said.add ( "On in Windows for this monitor" );

	if ( facts.measured && facts.most > 0.0f )
		said.add ( ", up to " ).number ( static_cast < int64_t > ( stock::round ( facts.most ) ) ).add ( " nits" );

	return stock::text ( said.get ( ), said.size ( ) );

}