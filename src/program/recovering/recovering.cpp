#include "program/recovering/recovering.h"
#include "os/process/console/console.h"
#include "os/time/clock/clock.h"
#include "os/window/dialogs/dialogs.h"
#include "stock/strings/writer/writer.h"

gpu::device program::recovering_open ( const gpu::device_options& wanted, bool again, stock::text& why ) {

	gpu::device on = gpu::device_open ( wanted, why );

	for ( int32_t i = 0; again && i < RECOVERING_TRIES && !gpu::device_valid ( on ); i++ ) {

		os::clock_rest_until ( os::clock_now ( ) + RECOVERING_REST );
		on = gpu::device_open ( wanted, why );

	}

	return on;

}

void program::recovering_missing ( const stock::text& title, const stock::text& why, bool shown ) {

	stock::text said = stock::writer ( ).add ( "no GPU device: " ).add ( why ).letter ( '\n' ).take ( );

	os::console_write ( said.get ( ), said.size ( ) );

	if ( shown )
		os::dialog_tell ( title, stock::writer ( ).add ( title ).add ( " needs a graphics card with a driver for Vulkan 1.3. Update the graphics driver and start again.\n\n" ).add ( why ).take ( ) );

}

bool program::recovering_goes_on ( recovery_count& count, int64_t now ) {

	count.soon = now - count.opened < RECOVERING_SOON ? count.soon + 1 : 0;

	stock::text said ( count.soon < RECOVERING_MOST ? "lathe: the graphics card stopped answering and is opened again\n" : "lathe: the graphics card stopped answering again and again\n" );

	os::console_error ( said.get ( ), said.size ( ) );

	return count.soon < RECOVERING_MOST;

}