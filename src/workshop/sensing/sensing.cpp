#include "workshop/sensing/sensing.h"
#include "sdk/lathe/lathe.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

constinit const char* const workshop::sensing_families [ SENSING_FAMILIES ] = { "Pad", "Xbox pad", "DualShock 4", "DualSense", "Switch Pro pad", "Left Joy-Con", "Right Joy-Con" };

void workshop::sensing_take ( sensing_sheet& sheet, int64_t now ) {

	input::change_log& log = sheet.seen.changes;

	sheet.now = now;

	for ( int32_t i = 0; i < log.count; i++ ) {

		const input::device_change& one = log.changes [ i ];

		if ( !sheet.recent.empty ( ) && sensing_same ( sheet.recent.back ( ), one ) ) {

			input::device_change& last = sheet.recent.back ( );

			last.time = one.time;
			last.dx += one.dx;
			last.dy += one.dy;
			last.after = one.after;

			continue;

		}

		if ( sheet.recent.count ( ) == SENSING_KEPT )
			sheet.recent.remove ( 0 );

		sheet.recent.push ( one );

	}

	log.count = 0;

}

bool workshop::sensing_same ( const input::device_change& a, const input::device_change& b ) {

	bool flows = a.kind == input::change_kind::MOTION || a.kind == input::change_kind::PAD_AXIS || a.kind == input::change_kind::PAD_TURN;

	return flows && a.kind == b.kind && a.pad == b.pad && a.code == b.code && b.time - a.time < SENSING_RUN;

}

stock::text workshop::sensing_change ( const input::device_change& one ) {

	stock::writer said;
	bool pad = one.kind == input::change_kind::PAD_BUTTON || one.kind == input::change_kind::PAD_AXIS || one.kind == input::change_kind::PAD_TURN;

	if ( pad )
		said.add ( "Pad " ).number ( one.pad + 1 ).add ( ", " );

	switch ( one.kind ) {

		case input::change_kind::KEY:
			said.add ( os::key_name ( static_cast < os::key > ( one.code ) ) );
			break;

		case input::change_kind::MOUSE:
			said.add ( input::devices_mouse_name ( static_cast < os::mouse_button > ( one.code ) ) ).add ( " mouse button" );
			break;

		case input::change_kind::MOTION:
			said.add ( "mouse moved " ).fixed ( static_cast < double > ( one.dx ), 0 ).add ( ", " ).fixed ( static_cast < double > ( one.dy ), 0 );
			break;

		case input::change_kind::PAD_BUTTON:
			said.add ( os::pad_button_name ( static_cast < os::pad_button > ( one.code ) ) );
			break;

		case input::change_kind::PAD_AXIS:
			said.add ( os::pad_axis_name ( static_cast < os::pad_axis > ( one.code ) ) ).add ( " to " ).fixed ( static_cast < double > ( one.after ), 2 );
			break;

		case input::change_kind::PAD_TURN:
			said.add ( "turned " ).fixed ( static_cast < double > ( one.dx * 180.0f / LATHE_PI ), 1 ).add ( ", " ).fixed ( static_cast < double > ( one.dy * 180.0f / LATHE_PI ), 1 ).add ( " degrees" );
			break;

	}

	if ( one.kind == input::change_kind::KEY || one.kind == input::change_kind::MOUSE || one.kind == input::change_kind::PAD_BUTTON )
		said.add ( one.down ? " down" : " up" );

	return said.take ( );

}

stock::text workshop::sensing_keyboard ( const input::device_state& of ) {

	stock::writer said;

	for ( int32_t i = 1; i < DEVICES_KEYS; i++ )
		if ( of.keys [ i ] )
			said.add ( said.size ( ) > 0 ? ", " : "" ).add ( os::key_name ( static_cast < os::key > ( i ) ) );

	for ( int32_t i = 0; i < DEVICES_MOUSE; i++ )
		if ( of.mouse [ i ] )
			said.add ( said.size ( ) > 0 ? ", " : "" ).add ( input::devices_mouse_name ( static_cast < os::mouse_button > ( i ) ) ).add ( " mouse button" );

	return said.size ( ) > 0 ? said.take ( ) : stock::text ( "Nothing held" );

}

stock::text workshop::sensing_buttons ( const os::pad_state& of ) {

	stock::writer said;

	for ( int32_t i = 0; i < 64; i++ )
		if ( ( of.buttons >> i & 1u ) != 0 )
			said.add ( said.size ( ) > 0 ? ", " : "" ).add ( os::pad_button_name ( static_cast < os::pad_button > ( i ) ) );

	return said.size ( ) > 0 ? said.take ( ) : stock::text ( "Nothing held" );

}

stock::text workshop::sensing_axes ( const os::pad_state& of ) {

	stock::writer said;

	for ( int32_t i = 0; i < static_cast < int32_t > ( os::pad_axis::COUNT ); i++ )
		if ( i <= static_cast < int32_t > ( os::pad_axis::RIGHT_TRIGGER ) || of.axes [ i ] != 0.0f )
			said.add ( said.size ( ) > 0 ? ", " : "" ).add ( os::pad_axis_name ( static_cast < os::pad_axis > ( i ) ) ).letter ( ' ' ).fixed ( static_cast < double > ( of.axes [ i ] ), 2 );

	return said.take ( );

}

stock::text workshop::sensing_battery ( const os::pad_state& of ) {

	if ( of.battery < 0.0f )
		return stock::text ( );

	return stock::writer ( ).add ( ", battery " ).number ( stock::round_to_int64 ( static_cast < double > ( of.battery ) * 100.0 ) ).add ( of.charging ? "%, charging" : "%" ).take ( );

}