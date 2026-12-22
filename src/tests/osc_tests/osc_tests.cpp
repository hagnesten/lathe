#include "tests/osc_tests/osc_tests.h"
#include "os/network/sockets/sockets.h"
#include "play/control/control.h"
#include "play/hearing/hearing.h"
#include "sound/control/osc/osc.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

void tests::osc_bytes_match_the_standard ( check& report ) {

	const uint8_t tuned [ 32 ] = { '/', 'o', 's', 'c', 'i', 'l', 'l', 'a', 't', 'o', 'r', '/', '4', '/', 'f', 'r', 'e', 'q', 'u', 'e', 'n', 'c', 'y', 0, ',', 'f', 0, 0, 0x43, 0xdc, 0, 0 };
	const uint8_t mixed [ 40 ] = { '/', 'f', 'o', 'o', 0, 0, 0, 0, ',', 'i', 'i', 's', 'f', 'f', 0, 0, 0, 0, 3, 0xe8, 0xff, 0xff, 0xff, 0xff, 'h', 'e', 'l', 'l', 'o', 0, 0, 0, 0x3f, 0x9d, 0xf3, 0xb6, 0x40, 0xb5, 0xb2, 0x2d };
	stock::list < uint8_t > bytes;
	stock::list < lathe::osc_message > read;

	report.expect ( sound::osc_write ( lathe::osc_message ( "/oscillator/4/frequency" ).add ( 440.0f ), bytes ) && bytes.count ( ) == 32 && stock::bytes_compare ( bytes.data ( ), tuned, 32 ) == 0, "the standard's first example is written byte for byte" );
	report.expect ( sound::osc_read ( mixed, 40, read ) && read.count ( ) == 1 && read [ 0 ].is ( "/foo" ) && read [ 0 ].count == 5, "and its second is read" );
	report.expect ( read [ 0 ].values [ 0 ].whole == 1000 && read [ 0 ].values [ 1 ].whole == -1 && stock::equal ( read [ 0 ].text ( 2 ), "hello" ) && read [ 0 ].number ( 3 ) == 1.234f && read [ 0 ].number ( 4 ) == 5.678f, "with its five values" );
	bytes.clear ( );
	report.expect ( sound::osc_write ( read [ 0 ], bytes ) && bytes.count ( ) == 40 && stock::bytes_compare ( bytes.data ( ), mixed, 40 ) == 0, "and written back the same" );

}

void tests::osc_reads_every_kind_and_nested_bundles ( check& report ) {

	const uint8_t packet [ 100 ] = {
		'#', 'b', 'u', 'n', 'd', 'l', 'e', 0, 0, 0, 0, 0, 0, 0, 0, 1,
		0, 0, 0, 40, '/', 'a', 0, 0, ',', 'h', 'd', 'T', 'F', 'N', 'b', 0, 0, 0, 0, 0, 0, 0, 0, 7, 0x3f, 0xe0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 1, 2, 3, 4, 5, 0, 0, 0,
		0, 0, 0, 32, '#', 'b', 'u', 'n', 'd', 'l', 'e', 0, 0, 0, 0, 0, 0, 0, 0, 1,
		0, 0, 0, 12, '/', 'b', 0, 0, ',', 'i', 0, 0, 0, 0, 0, 9
	};
	stock::list < lathe::osc_message > read;

	if ( !report.expect ( sound::osc_read ( packet, 96, read ) && read.count ( ) == 2, "a bundle inside a bundle gives both messages" ) )
		return;

	report.expect ( read [ 0 ].count == 6 && read [ 0 ].values [ 0 ].whole == 7 && read [ 0 ].number ( 1 ) == 0.5f && read [ 0 ].values [ 2 ].whole == 1 && read [ 0 ].values [ 3 ].kind == lathe::osc_kind::SWITCH && read [ 0 ].values [ 3 ].whole == 0 && read [ 0 ].values [ 4 ].kind == lathe::osc_kind::NOTHING, "long whole numbers, doubles, switches and nothing are read" );
	report.expect ( read [ 0 ].values [ 5 ].kind == lathe::osc_kind::NOTHING && read [ 1 ].is ( "/b" ) && read [ 1 ].number ( 0 ) == 9.0f, "raw bytes are stepped over" );

}

void tests::osc_refuses_damaged_packets ( check& report ) {

	const uint8_t good [ 24 ] = { '/', 'g', 'o', 0, ',', 's', 'i', 'f', 0, 0, 0, 0, 'h', 'i', 0, 0, 0, 0, 0, 1, 0x3f, 0x80, 0, 0 };
	stock::list < lathe::osc_message > read;
	stock::list < uint8_t > deep;
	int32_t cut = 0;

	report.expect ( sound::osc_read ( good, 24, read ), "a whole packet is read" );

	for ( int32_t size = 0; size < 24; size++ )
		cut += sound::osc_read ( good, size, read ) ? 1 : 0;

	report.same ( cut, 1, "of every shorter one only the bare address is" );

	for ( int32_t i = 0; i < 40; i++ ) {

		const uint8_t head [ 16 ] = { '#', 'b', 'u', 'n', 'd', 'l', 'e', 0 };
		uint8_t size [ 4 ] = { 0, 0, 0, 0 };
		int32_t rest = ( 39 - i ) * 20;

		size [ 2 ] = static_cast < uint8_t > ( rest >> 8 );
		size [ 3 ] = static_cast < uint8_t > ( rest );
		deep.add ( head, 16 );
		deep.add ( size, 4 );

	}

	report.expect ( !sound::osc_read ( deep.data ( ), deep.count ( ), read ), "bundles nested without end are refused" );

	stock::list < uint8_t > bytes;

	report.expect ( !sound::osc_write ( lathe::osc_message ( "volume" ), bytes ), "an address without its slash is not sent" );

}

void tests::osc_goes_between_two_games ( check& report ) {

	play::hearing_state here;
	play::hearing_state there;
	os::udp_socket probe;
	os::net_address free;
	lathe::osc_message got;
	lathe::osc_request asked;
	int32_t heard = 0;

	if ( !report.expect ( os::udp_open ( probe, os::address_loopback ( os::address_family::V4, 0 ) ) == os::socket_error::NONE && os::udp_local ( probe, free ) == os::socket_error::NONE, "a free port is found" ) )
		return;

	os::udp_close ( probe );
	asked.port = free.port;
	asked.network = true;
	report.expect ( play::control_ask ( &there, asked ) == 1, there.problem.get ( ) );

	os::net_address local;

	report.expect ( os::udp_local ( there.control.ears, local ) == os::socket_error::NONE && os::address_is_loopback ( local ), "a silent run listens to this computer only" );

	stock::text to = os::address_print ( free );

	asked.act = lathe::osc_act::SEND;
	asked.to = to.get ( );

	for ( int32_t i = 0; i < 3; i++ ) {

		lathe::osc_message one = lathe::osc_message ( "/fader" ).add ( static_cast < float > ( i ) * 0.25f );

		asked.from = &one;
		report.expect ( play::control_ask ( &here, asked ) == 1, here.problem.get ( ) );

	}

	asked.act = lathe::osc_act::READ;
	asked.into = &got;

	for ( int32_t tries = 0; tries < 200 && heard < 3; tries++ ) {

		os::udp_socket* wait = &there.control.ears;
		bool ready = false;

		if ( there.control.next >= there.control.waiting.count ( ) )
			os::udp_wait ( &wait, 1, 10000000, &ready );

		if ( play::control_ask ( &there, asked ) == 0 )
			continue;

		report.expect ( got.is ( "/fader" ) && got.number ( 0 ) == static_cast < float > ( heard ) * 0.25f, "each message arrives in its order" );
		heard++;

	}

	report.same ( heard, 3, "all three arrive" );
	report.expect ( play::control_ask ( &there, asked ) == 0, "and nothing more" );
	asked.act = lathe::osc_act::SEND;
	asked.to = "nowhere";
	report.expect ( play::control_ask ( &here, asked ) == 0 && here.problem == "control messages: it is sent to an address and a port, such as 127.0.0.1:9000", here.problem.get ( ) );
	asked.act = lathe::osc_act::CLOSE;
	play::control_ask ( &there, asked );
	report.expect ( !os::udp_is_open ( there.control.ears ), "closing lets go of the port" );

}

void tests::osc_tests ( suite& all ) {

	all.add ( "osc_bytes_match_the_standard", osc_bytes_match_the_standard );
	all.add ( "osc_reads_every_kind_and_nested_bundles", osc_reads_every_kind_and_nested_bundles );
	all.add ( "osc_refuses_damaged_packets", osc_refuses_damaged_packets );
	all.add ( "osc_goes_between_two_games", osc_goes_between_two_games );

}