#include "workshop/views/devices/devices.h"
#include "workshop/sensing/sensing.h"
#include "workshop/views/mixer/mixer.h"
#include "gui/widgets/boxes/boxes.h"
#include "gui/widgets/label/label.h"
#include "stock/strings/writer/writer.h"

void workshop::views_devices ( shell& made ) {

	const input::device_frame& seen = made.sensing.seen;
	int32_t pads = 0;

	made.sensing.on = true;
	gui::label ( made.ui, "Keyboard and mouse" );
	views_devices_line ( made, "Held", sensing_keyboard ( seen ).get ( ) );

	for ( int32_t pad = 0; pad < DEVICES_PADS; pad++ ) {

		if ( !seen.connected [ pad ] )
			continue;

		views_devices_pad ( made, pad );
		pads++;

	}

	if ( pads == 0 )
		gui::label ( made.ui, "No pad is connected", gui::tone::TEXT_DIM );

	views_devices_recent ( made );

}

void workshop::views_devices_pad ( shell& made, int32_t pad ) {

	const input::device_frame& seen = made.sensing.seen;
	const os::pad_state& state = seen.pads [ pad ];
	const play::play_state& play = shell_steered ( made );
	int32_t player = play.playing && play.shared ? input::seating_player ( play.seats, pad + 1 ) : -1;
	stock::writer head;

	head.add ( "Pad " ).number ( pad + 1 ).add ( ", " ).add ( sensing_families [ static_cast < int32_t > ( seen.families [ pad ] ) ] ).add ( sensing_battery ( state ) );

	if ( player >= 0 )
		head.add ( ", player " ).number ( player + 1 );

	gui::label ( made.ui, head.get ( ) );
	views_devices_line ( made, "Held", sensing_buttons ( state ).get ( ) );
	views_devices_line ( made, "Axes", sensing_axes ( state ).get ( ) );

	if ( state.gyro [ 0 ] != 0.0f || state.gyro [ 1 ] != 0.0f || state.gyro [ 2 ] != 0.0f )
		views_devices_line ( made, "Turning", stock::writer ( ).fixed ( static_cast < double > ( state.gyro [ 0 ] ), 2 ).add ( ", " ).fixed ( static_cast < double > ( state.gyro [ 1 ] ), 2 ).add ( ", " ).fixed ( static_cast < double > ( state.gyro [ 2 ] ), 2 ).add ( " radians a second" ).take ( ).get ( ) );

	for ( const os::pad_touch& one : state.touches )
		if ( one.down )
			views_devices_line ( made, "Finger", stock::writer ( ).fixed ( static_cast < double > ( one.x ), 2 ).add ( ", " ).fixed ( static_cast < double > ( one.y ), 2 ).take ( ).get ( ) );

}

void workshop::views_devices_recent ( shell& made ) {

	const sensing_sheet& sheet = made.sensing;

	gui::label ( made.ui, "Latest changes" );

	if ( sheet.recent.empty ( ) )
		gui::label ( made.ui, "Press a key or move a stick", gui::tone::TEXT_DIM );

	for ( int32_t i = sheet.recent.count ( ) - 1; i >= 0; i-- ) {

		const input::device_change& one = sheet.recent [ i ];
		stock::text ago = stock::writer ( ).fixed ( static_cast < double > ( sheet.now - one.time ) / 1.0e9, 2 ).add ( " s ago" ).take ( );

		views_devices_line ( made, ago.get ( ), sensing_change ( one ).get ( ) );

	}

}

void workshop::views_devices_line ( shell& made, const char* name, const char* words ) {

	views_mixer_named ( made, name );

	int32_t at = gui::label ( made.ui, words );

	views_mixer_fill ( made.ui, at );
	made.ui.nodes [ at ].cut_end = true;
	gui::end ( made.ui );

}