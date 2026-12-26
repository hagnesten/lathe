#include "os/process/crashing/crashing.h"
#include "os/windows/files/files.h"
#include "os/windows/kernel/kernel.h"
#include "os/linux/kernel/kernel.h"
#include "stock/memory/bytes/bytes.h"

constinit os::crash_page os::crashing_page;

bool os::crashing_begin ( const stock::text& path, const stock::text& about ) {

	crash_page& page = crashing_page;

	page.on.store ( false );

	if ( path.empty ( ) || path.size ( ) >= CRASHING_PATH )
		return false;

	crashing_copy ( page.path, CRASHING_PATH, path );
	crashing_copy ( page.about, CRASHING_ABOUT, about );
	page.told.store ( 0 );
	page.line.store ( 0 );
	page.tick.store ( 0 );
	page.size = 0;

	if ( !crashing_watch ( path ) )
		return false;

	page.on.store ( true );

	return true;

}

void os::crashing_end ( ) {

	if ( !crashing_page.on.load ( ) )
		return;

	crashing_page.on.store ( false );
	crashing_unwatch ( );

}

void os::crashing_tick ( int64_t tick ) {

	crashing_page.tick.store ( tick );

}

void os::crashing_say ( const stock::text& words ) {

	uint32_t line = crashing_page.line.load ( );

	crashing_copy ( crashing_page.lines [ line % CRASHING_LINES ], CRASHING_LINE, words );
	crashing_page.line.store ( line + 1 );

}

void os::crashing_copy ( char* to, int32_t room, const stock::text& from ) {

	int32_t size = from.size ( ) < room ? from.size ( ) : room - 1;

	while ( size > 0 && size < from.size ( ) && ( static_cast < uint8_t > ( from [ size ] ) & 0xC0u ) == 0x80u )
		size--;

	stock::bytes_copy ( to, from.get ( ), size );
	to [ size ] = 0;

}

void os::crashing_put ( const char* words ) {

	crash_page& page = crashing_page;

	for ( int32_t i = 0; words [ i ] && page.size < CRASHING_TEXT; i++ )
		page.text [ page.size++ ] = words [ i ];

}

void os::crashing_put_number ( uint64_t value, uint32_t base ) {

	char digits [ 24 ];
	int32_t at = 23;

	digits [ at ] = 0;

	do {

		uint32_t digit = static_cast < uint32_t > ( value % base );

		digits [ --at ] = static_cast < char > ( digit < 10 ? '0' + digit : 'a' + digit - 10 );
		value /= base;

	} while ( value > 0 && at > 0 );

	crashing_put ( digits + at );

}

void os::crashing_put_place ( uint64_t at ) {

	uint64_t size = 0;
	uint64_t from = crashing_image ( size );
	bool inside = at >= from && at < from + size;

	crashing_put ( inside ? "program+0x" : "0x" );
	crashing_put_number ( inside ? at - from : at, 16 );

}

bool os::crashing_inside ( uint64_t at ) {

	uint64_t size = 0;
	uint64_t from = crashing_image ( size );

	return at >= from && at < from + size;

}

void os::crashing_report ( const char* kind, uint64_t at, uint64_t touched, bool touches, int32_t frames ) {

	crash_page& page = crashing_page;
	uint32_t line = page.line.load ( );
	uint32_t first = line > CRASHING_LINES ? line - CRASHING_LINES : 0;

	page.size = 0;
	crashing_put ( page.about );
	crashing_put ( "\nwhat       " );
	crashing_put ( kind );

	if ( touches ) {

		crashing_put ( " at address 0x" );
		crashing_put_number ( touched, 16 );

	}

	crashing_put ( "\nwhere      " );
	crashing_put_place ( at );
	crashing_put ( "\ntick       " );
	crashing_put_number ( static_cast < uint64_t > ( page.tick.load ( ) ), 10 );
	crashing_put ( "\n\nThe calls that led there, the newest first:\n" );

	for ( int32_t i = 0; i < frames; i++ ) {

		crashing_put ( "  " );
		crashing_put_place ( page.frames [ i ] );
		crashing_put ( "\n" );

	}

	crashing_put ( "\nThe newest lines of the log:\n" );

	for ( uint32_t i = first; i != line; i++ ) {

		crashing_put ( "  " );
		crashing_put ( page.lines [ i % CRASHING_LINES ] );
		crashing_put ( "\n" );

	}

	crashing_store ( );

}

#if defined ( _WIN32 )

extern "C" const uint8_t __ImageBase;

extern "C" int32_t __stdcall crashing_heard ( os::win32_fault* fault ) {

	os::crash_page& page = os::crashing_page;

	if ( !page.on.load ( ) || page.told.exchange ( 1 ) != 0 || !fault || !fault->record )
		return 0;

	const os::win32_fault_record& record = *fault->record;
	bool touches = record.code == WIN32_FAULT_ACCESS && record.count >= 2;
	const char* kind = "an error of its own";
	void* frames [ CRASHING_FRAMES ];

	if ( record.code == WIN32_FAULT_ACCESS )
		kind = !touches ? "memory it does not have" : record.given [ 0 ] == 0 ? "read memory it does not have" : record.given [ 0 ] == 1 ? "wrote memory it does not have" : "ran memory that holds no code";
	else if ( record.code == WIN32_FAULT_STACK )
		kind = "calls went too deep";
	else if ( record.code == WIN32_FAULT_CODE )
		kind = "a check failed or the code is damaged";
	else if ( record.code == WIN32_FAULT_DIVIDE )
		kind = "divided a whole number by zero";

	int32_t count = RtlCaptureStackBackTrace ( 0, CRASHING_FRAMES, frames, nullptr );

	for ( int32_t i = 0; i < count; i++ )
		page.frames [ i ] = reinterpret_cast < uint64_t > ( frames [ i ] );

	os::crashing_report ( kind, reinterpret_cast < uint64_t > ( record.address ), touches ? record.given [ 1 ] : 0, touches, count );

	return 0;

}

bool os::crashing_watch ( const stock::text& path ) {

	stock::list < wchar_t > wide;
	uint32_t room = CRASHING_STACK;

	if ( win32_path ( path, wide ) != file_error::NONE || wide.count ( ) > CRASHING_PATH )
		return false;

	stock::bytes_copy ( crashing_page.wide, wide.data ( ), wide.count ( ) * static_cast < int32_t > ( sizeof ( wchar_t ) ) );
	SetThreadStackGuarantee ( &room );
	SetUnhandledExceptionFilter ( crashing_heard );

	return true;

}

void os::crashing_unwatch ( ) {

	SetUnhandledExceptionFilter ( nullptr );

}

uint64_t os::crashing_image ( uint64_t& size ) {

	const uint8_t* base = &__ImageBase;
	uint32_t header = 0;
	uint32_t whole = 0;

	stock::bytes_copy ( &header, base + WIN32_IMAGE_HEADER, sizeof ( header ) );
	stock::bytes_copy ( &whole, base + header + WIN32_IMAGE_SIZE, sizeof ( whole ) );
	size = whole;

	return reinterpret_cast < uint64_t > ( base );

}

void os::crashing_store ( ) {

	uint32_t written = 0;
	void* file = CreateFileW ( crashing_page.wide, WIN32_GENERIC_WRITE, 0, nullptr, WIN32_CREATE_ALWAYS, WIN32_ATTRIBUTE_NORMAL, nullptr );

	if ( file == WIN32_HANDLE_NONE )
		return;

	WriteFile ( file, crashing_page.text, static_cast < uint32_t > ( crashing_page.size ), &written, nullptr );
	CloseHandle ( file );

}

#elif defined ( __linux__ )

extern "C" const uint8_t __executable_start;

extern "C" const uint8_t etext;

extern "C" __attribute__ ( ( naked ) ) void crashing_return ( ) {

	__asm__ volatile ( "movl $15, %eax\n\tsyscall" );

}

extern "C" void crashing_heard ( int32_t kind, const uint8_t* facts, const uint8_t* context ) {

	os::crash_page& page = os::crashing_page;
	uint64_t touched = 0;
	uint64_t stack = 0;
	uint64_t at = 0;
	int32_t count = 0;

	if ( !page.on.load ( ) || page.told.exchange ( 1 ) != 0 )
		return;

	stock::bytes_copy ( &touched, facts + LINUX_FAULT_TOUCHED, 8 );
	stock::bytes_copy ( &stack, context + LINUX_FAULT_STACK, 8 );
	stock::bytes_copy ( &at, context + LINUX_FAULT_PLACE, 8 );
	stack &= ~7ull;

	for ( int32_t deep = 0; deep < CRASHING_DEEPEST && count < CRASHING_FRAMES; deep++ ) {

		uint64_t size = CRASHING_PAGE - ( stack & ( CRASHING_PAGE - 1 ) );
		os::linux_piece here = { page.words, size };
		os::linux_piece there = { reinterpret_cast < void* > ( stack ), size };
		int64_t read = os::linux_call ( LINUX_CALL_READ_PROCESS, os::linux_call ( LINUX_CALL_GETPID ), &here, 1, &there, 1, 0 );

		for ( int64_t i = 0; i < read / 8 && count < CRASHING_FRAMES; i++ )
			if ( os::crashing_inside ( page.words [ i ] ) )
				page.frames [ count++ ] = page.words [ i ];

		if ( read < static_cast < int64_t > ( size ) )
			break;

		stack += size;

	}

	os::crashing_report ( kind == LINUX_SIGSEGV || kind == LINUX_SIGBUS ? "used memory it does not have" : kind == LINUX_SIGFPE ? "divided a whole number by zero" : "a check failed or the code is damaged", at, touched, kind == LINUX_SIGSEGV || kind == LINUX_SIGBUS, count );

}

bool os::crashing_watch ( const stock::text& ) {

	const int32_t kinds [ 4 ] = { LINUX_SIGSEGV, LINUX_SIGBUS, LINUX_SIGFPE, LINUX_SIGILL };
	linux_signal_stack aside;
	linux_signal_action heard;

	aside.from = crashing_page.stack;
	aside.size = CRASHING_STACK;
	linux_call ( LINUX_CALL_SIGNAL_STACK, &aside, nullptr );
	heard.handler = reinterpret_cast < uint64_t > ( crashing_heard );
	heard.flags = LINUX_SIGNAL_RESTORER | LINUX_SIGNAL_FACTS | LINUX_SIGNAL_ASIDE | LINUX_SIGNAL_ONCE;
	heard.restorer = reinterpret_cast < uint64_t > ( crashing_return );

	for ( int32_t kind : kinds )
		linux_call ( LINUX_CALL_SIGNAL_ACTION, kind, &heard, nullptr, 8 );

	return true;

}

void os::crashing_unwatch ( ) {

	const int32_t kinds [ 4 ] = { LINUX_SIGSEGV, LINUX_SIGBUS, LINUX_SIGFPE, LINUX_SIGILL };
	linux_signal_action usual;

	for ( int32_t kind : kinds )
		linux_call ( LINUX_CALL_SIGNAL_ACTION, kind, &usual, nullptr, 8 );

}

uint64_t os::crashing_image ( uint64_t& size ) {

	size = static_cast < uint64_t > ( &etext - &__executable_start );

	return reinterpret_cast < uint64_t > ( &__executable_start );

}

void os::crashing_store ( ) {

	int64_t file = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, crashing_page.path, LINUX_O_WRONLY | LINUX_O_CREAT | LINUX_O_TRUNC | LINUX_O_CLOEXEC, 0644 );

	if ( file < 0 )
		return;

	linux_call ( LINUX_CALL_WRITE, file, crashing_page.text, crashing_page.size );
	linux_call ( LINUX_CALL_CLOSE, file );

}

#endif