#include "tests/second_program/second_program.h"
#include "tests/clipboard_tests/clipboard_tests.h"
#include "tests/screen_reader_tests/screen_reader_tests.h"
#include "tests/suite/suite.h"
#include "os/window/private_desk/private_desk.h"
#include "os/window/window/window.h"
#include "os/window/clipboard/clipboard.h"
#include "os/process/console/console.h"
#include "os/process/machine_lock/machine_lock.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/codecs/hex/hex.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

int32_t tests::second_program ( const stock::list < stock::text >& arguments ) {

	stock::text mode = arguments.count ( ) > 2 ? arguments [ 2 ] : stock::text ( );

	if ( mode == "clipboard" )
		return second_clipboard ( );

	if ( mode == "paste" )
		return second_paste ( );

	if ( mode == "copy" )
		return second_copy ( arguments );

	if ( mode == "drop" )
		return second_drop ( arguments );

	if ( mode == "reader" )
		return second_reader ( arguments );

	return 2;

}

int32_t tests::second_clipboard ( ) {

	os::private_desk desk;
	stock::text why;
	stock::writer out;
	void* held = os::machine_lock ( SECOND_PROGRAM_LOCK, SECOND_PROGRAM_WAIT );

	if ( !held || !os::private_desk_enter ( desk, why ) ) {

		out.add ( "skip " ).add ( held ? why.get ( ) : "another run held the service window station's clipboard for a minute" ).letter ( '\n' );
		os::console_write ( out.get ( ), out.size ( ) );

		if ( held )
			os::machine_unlock ( held );

		return 3;

	}

	int32_t failed = 0;

	{

		check report;

		report.expect ( os::desk_peer_clear ( ), "the service window station's clipboard is emptied of what an earlier run left" );
		clipboard_inside ( report, desk, out );
		report.expect ( os::desk_peer_clear ( ), "and emptied again at the end" );

		for ( const stock::text& one : report.failures )
			out.add ( "FAIL " ).add ( one ).letter ( '\n' );

		if ( !report.skipped.empty ( ) )
			out.add ( "skip " ).add ( report.skipped ).letter ( '\n' );

		failed = report.failures.count ( );

	}

	os::private_desk_leave ( desk );
	os::machine_unlock ( held );
	out.add ( "done\n" );
	os::console_write ( out.get ( ), out.size ( ) );

	return failed == 0 ? 0 : 1;

}

int32_t tests::second_paste ( ) {

	os::desk_pasted got;
	stock::writer out;

	if ( !os::desk_peer_paste ( got ) )
		return 1;

	out.add ( "wide " ).number ( got.wide ? 1 : 0 ).letter ( '\n' ).add ( "units " );

	for ( uint16_t unit : got.units )
		out.hex ( unit, 4 );

	out.letter ( '\n' ).add ( "narrow " ).number ( got.narrow ? 1 : 0 ).letter ( '\n' );
	out.add ( "bytes " ).add ( stock::hex_write ( got.bytes.data ( ), got.bytes.count ( ) ) ).letter ( '\n' );
	out.add ( "locale " ).number ( got.locale ).letter ( '\n' );
	out.add ( "page " ).number ( got.page ).letter ( '\n' );
	out.add ( "owner " ).number ( got.owner ).letter ( '\n' );
	out.add ( "formats " ).number ( got.formats ).letter ( '\n' );
	os::console_write ( out.get ( ), out.size ( ) );

	return 0;

}

int32_t tests::second_copy ( const stock::list < stock::text >& arguments ) {

	stock::text kind = arguments.count ( ) > 3 ? arguments [ 3 ] : stock::text ( );
	stock::text words;
	stock::list < wchar_t > wide;
	stock::list < uint16_t > units;

	if ( kind == "ansi" && arguments.count ( ) > 5 ) {

		stock::list < uint8_t > bytes;

		if ( !stock::hex_read ( arguments [ 4 ].get ( ), arguments [ 4 ].size ( ), bytes ) )
			return 2;

		return os::desk_peer_copy ( nullptr, 0, reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), static_cast < uint32_t > ( second_number ( arguments [ 5 ] ) ) ) ? 0 : 1;

	}

	if ( kind == "unicode" && arguments.count ( ) > 4 )
		stock::widen ( arguments [ 4 ].get ( ), arguments [ 4 ].size ( ), wide );
	else if ( kind == "long" && arguments.count ( ) > 4 )
		clipboard_long_text ( words, static_cast < int32_t > ( second_number ( arguments [ 4 ] ) ) );
	else
		return 2;

	if ( kind == "long" )
		os::clipboard_to_wide ( words, wide );

	for ( int32_t i = 0; i < wide.count ( ) && wide [ i ] != 0; i++ )
		units.push ( static_cast < uint16_t > ( wide [ i ] ) );

	return os::desk_peer_copy ( units.data ( ), units.count ( ), nullptr, 0, 0 ) ? 0 : 1;

}

int32_t tests::second_drop ( const stock::list < stock::text >& arguments ) {

	if ( arguments.count ( ) < 7 )
		return 2;

	stock::list < stock::text > paths;
	void* window = reinterpret_cast < void* > ( static_cast < uintptr_t > ( second_number ( arguments [ 3 ] ) ) );

	for ( int32_t i = 7; i < arguments.count ( ); i++ )
		paths.push ( arguments [ i ] );

	return os::desk_peer_drop ( window, static_cast < int32_t > ( second_number ( arguments [ 4 ] ) ), static_cast < int32_t > ( second_number ( arguments [ 5 ] ) ), paths, arguments [ 6 ] == "wide" ) ? 0 : 1;

}

os::spawn_settings tests::second_settings ( const char* mode, const stock::text& desktop ) {

	os::spawn_settings settings;

	os::program_path ( settings.program );
	settings.arguments.push ( stock::text ( "--second-program" ) );
	settings.arguments.push ( stock::text ( mode ) );
	settings.desktop = desktop;

	return settings;

}

bool tests::second_run ( const os::spawn_settings& settings, stock::text& output, uint32_t& id ) {

	os::process child;

	output = stock::text ( );
	id = 0;

	if ( !child.start ( settings ) )
		return false;

	int64_t until = os::clock_now ( ) + SECOND_PROGRAM_WAIT;

	id = child.id ( );

	while ( !child.wait ( SECOND_PROGRAM_TICK ) ) {

		os::window_pump ( );

		if ( os::clock_now ( ) > until ) {

			child.kill ( );
			child.wait ( SECOND_PROGRAM_WAIT );

			break;

		}

	}

	os::window_pump ( );
	output = child.output_text ( );

	return child.finished ( ) && !child.killed ( ) && child.exit_code ( ) == 0;

}

int64_t tests::second_number ( const stock::text& from ) {

	int64_t value = 0;

	for ( int32_t i = 0; i < from.size ( ) && from [ i ] >= '0' && from [ i ] <= '9'; i++ )
		value = value * 10 + ( from [ i ] - '0' );

	return value;

}

stock::text tests::second_line ( const stock::text& output, const char* name ) {

	stock::text wanted ( stock::writer ( ).add ( name ).letter ( ' ' ).get ( ) );
	int32_t at = 0;

	while ( at < output.size ( ) ) {

		int32_t end = output.find ( "\n", at );

		if ( end < 0 )
			end = output.size ( );

		if ( end - at >= wanted.size ( ) && stock::text ( output.get ( ) + at, wanted.size ( ) ) == wanted )
			return stock::text ( output.get ( ) + at + wanted.size ( ), end - at - wanted.size ( ) );

		at = end + 1;

	}

	return stock::text ( );

}

bool tests::second_pasted ( const stock::text& output, os::desk_pasted& out ) {

	stock::text units = second_line ( output, "units" );
	stock::text bytes = second_line ( output, "bytes" );
	stock::list < uint8_t > raw;

	out = os::desk_pasted ( );
	out.wide = second_line ( output, "wide" ) == "1";
	out.narrow = second_line ( output, "narrow" ) == "1";
	out.locale = static_cast < uint32_t > ( second_number ( second_line ( output, "locale" ) ) );
	out.page = static_cast < uint32_t > ( second_number ( second_line ( output, "page" ) ) );
	out.owner = static_cast < uint32_t > ( second_number ( second_line ( output, "owner" ) ) );
	out.formats = static_cast < int32_t > ( second_number ( second_line ( output, "formats" ) ) );

	if ( !stock::hex_read ( units.get ( ), units.size ( ), raw ) || ( raw.count ( ) & 1 ) )
		return false;

	for ( int32_t i = 0; i + 1 < raw.count ( ); i += 2 )
		out.units.push ( static_cast < uint16_t > ( raw [ i ] << 8 | raw [ i + 1 ] ) );

	if ( !stock::hex_read ( bytes.get ( ), bytes.size ( ), raw ) )
		return false;

	for ( uint8_t one : raw )
		out.bytes.push ( static_cast < char > ( one ) );

	return true;

}