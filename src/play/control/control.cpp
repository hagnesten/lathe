#include "play/control/control.h"
#include "play/hearing/hearing.h"
#include "sound/control/osc/osc.h"
#include "stock/strings/writer/writer.h"

play::control_desk::~control_desk ( ) {

	control_close ( *this );

}

bool play::control_listen ( control_desk& desk, int32_t port, bool network, stock::text& why ) {

	os::udp_close ( desk.ears );
	desk.waiting.clear ( );
	desk.next = 0;

	if ( port < 1 || port > 65535 ) {

		why = stock::text ( "a port is from 1 to 65535" );

		return false;

	}

	os::net_address at = network ? os::address_every ( os::address_family::V4, static_cast < uint16_t > ( port ) ) : os::address_loopback ( os::address_family::V4, static_cast < uint16_t > ( port ) );
	os::socket_error bad = os::udp_open ( desk.ears, at );

	if ( bad == os::socket_error::NONE )
		return true;

	why = stock::writer ( ).add ( "port " ).number ( port ).add ( " cannot be opened: " ).add ( os::socket_error_name ( bad ) ).take ( );

	return false;

}

void play::control_close ( control_desk& desk ) {

	os::udp_close ( desk.ears );
	os::udp_close ( desk.mouth );
	desk.waiting.clear ( );
	desk.next = 0;

}

void play::control_gather ( control_desk& desk ) {

	if ( !os::udp_is_open ( desk.ears ) )
		return;

	desk.room.resize ( SOCKETS_ROOM );

	for ( int32_t i = 0; i < CONTROL_TAKES_MOST && desk.waiting.count ( ) < CONTROL_KEPT; i++ ) {

		os::net_address from;
		int32_t got = 0;
		os::socket_error said = os::udp_receive ( desk.ears, desk.room.data ( ), desk.room.count ( ), got, from );
		int32_t before = desk.waiting.count ( );

		if ( said == os::socket_error::EMPTY || said == os::socket_error::CLOSED )
			return;

		if ( said == os::socket_error::NONE && sound::osc_read ( desk.room.data ( ), got, desk.waiting ) )
			continue;

		desk.waiting.resize ( before );
		desk.lost++;

	}

}

bool play::control_read ( control_desk& desk, lathe::osc_message& out ) {

	if ( desk.next >= desk.waiting.count ( ) ) {

		desk.waiting.clear ( );
		desk.next = 0;
		control_gather ( desk );

	}

	if ( desk.next >= desk.waiting.count ( ) )
		return false;

	out = desk.waiting [ desk.next++ ];

	return true;

}

bool play::control_send ( control_desk& desk, const char* to, const lathe::osc_message& one, stock::text& why ) {

	os::net_address at;
	stock::list < uint8_t > bytes;

	if ( !to || !os::address_parse ( to, at ) || at.port == 0 ) {

		why = stock::text ( "it is sent to an address and a port, such as 127.0.0.1:9000" );

		return false;

	}

	if ( !sound::osc_write ( one, bytes ) ) {

		why = stock::text ( "an address starts with /" );

		return false;

	}

	bool near = os::address_is_loopback ( at );

	if ( desk.mouth.family != at.family || desk.near != near )
		os::udp_close ( desk.mouth );

	desk.near = near;

	os::net_address own = near ? os::address_loopback ( at.family, 0 ) : os::address_every ( at.family, 0 );
	os::socket_error bad = os::udp_is_open ( desk.mouth ) ? os::socket_error::NONE : os::udp_open ( desk.mouth, own );

	if ( bad == os::socket_error::NONE )
		bad = os::udp_send ( desk.mouth, at, bytes.data ( ), bytes.count ( ) );

	if ( bad == os::socket_error::NONE )
		return true;

	why = stock::writer ( ).add ( "nothing could be sent to " ).add ( to ).add ( ": " ).add ( os::socket_error_name ( bad ) ).take ( );

	return false;

}

int32_t play::control_ask ( void* listener, const lathe::osc_request& asked ) {

	hearing_state& state = *static_cast < hearing_state* > ( listener );
	stock::text why;
	bool fine = false;

	switch ( asked.act ) {

		case lathe::osc_act::LISTEN:

			fine = control_listen ( state.control, asked.port, asked.network && state.aloud, why );

			break;

		case lathe::osc_act::READ:

			return asked.into && control_read ( state.control, *asked.into ) ? 1 : 0;

		case lathe::osc_act::SEND:

			fine = asked.from && control_send ( state.control, asked.to, *asked.from, why );

			break;

		case lathe::osc_act::CLOSE:

			control_close ( state.control );

			return 1;

	}

	if ( !fine )
		state.problem = stock::writer ( ).add ( "control messages: " ).add ( why ).take ( );

	return fine ? 1 : 0;

}