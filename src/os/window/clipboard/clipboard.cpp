#include "os/window/clipboard/clipboard.h"
#include "os/window/window/window.h"
#include "os/windows/window/window.h"
#include "os/time/clock/clock.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/bytes/bytes.h"

bool os::clipboard_open ( const window* owner ) {

	for ( int32_t i = 0; i < CLIPBOARD_TRIES; i++ ) {

		if ( OpenClipboard ( owner ? owner->handle : nullptr ) )
			return true;

		clock_rest ( CLIPBOARD_REST );

	}

	return false;

}

bool os::clipboard_read ( const window* owner, stock::text& out ) {

	out = stock::text ( );

	if ( !IsClipboardFormatAvailable ( WIN32_CF_UNICODETEXT ) || !clipboard_open ( owner ) )
		return false;

	void* data = GetClipboardData ( WIN32_CF_UNICODETEXT );
	const wchar_t* letters = data ? static_cast < const wchar_t* > ( GlobalLock ( data ) ) : nullptr;
	bool fine = letters != nullptr;

	if ( letters ) {

		int32_t most = static_cast < int32_t > ( GlobalSize ( data ) / sizeof ( wchar_t ) );
		int32_t amount = 0;

		while ( amount < most && letters [ amount ] )
			amount++;

		out = clipboard_from_wide ( letters, amount );
		GlobalUnlock ( data );

	}

	CloseClipboard ( );

	return fine;

}

bool os::clipboard_write ( const window* owner, const stock::text& words ) {

	stock::list < wchar_t > wide;

	clipboard_to_wide ( words, wide );

	size_t bytes = static_cast < size_t > ( wide.count ( ) ) * sizeof ( wchar_t );
	void* data = GlobalAlloc ( WIN32_GMEM_MOVEABLE, bytes );
	void* place = data ? GlobalLock ( data ) : nullptr;

	if ( !place ) {

		if ( data )
			GlobalFree ( data );

		return false;

	}

	stock::bytes_copy ( place, wide.data ( ), static_cast < int64_t > ( bytes ) );
	GlobalUnlock ( data );

	if ( !clipboard_open ( owner ) ) {

		GlobalFree ( data );

		return false;

	}

	bool fine = EmptyClipboard ( ) && SetClipboardData ( WIN32_CF_UNICODETEXT, data ) != nullptr;

	if ( !fine )
		GlobalFree ( data );

	CloseClipboard ( );

	return fine;

}

stock::text os::clipboard_from_wide ( const wchar_t* letters, int32_t amount ) {

	if ( !letters || amount <= 0 )
		return stock::text ( );

	stock::text whole = stock::narrow ( letters, amount );
	stock::writer kept;

	for ( int32_t i = 0; i < whole.size ( ); i++ ) {

		char letter = whole [ i ];

		if ( letter == 0 || ( letter == '\r' && i + 1 < whole.size ( ) && whole [ i + 1 ] == '\n' ) )
			continue;

		kept.letter ( letter == '\r' ? '\n' : letter );

	}

	return stock::text ( kept.get ( ), kept.size ( ) );

}

void os::clipboard_to_wide ( const stock::text& words, stock::list < wchar_t >& out ) {

	stock::list < wchar_t > wide;

	stock::widen ( words.get ( ), words.size ( ), wide );
	out.clear ( );

	for ( int32_t i = 0; i < wide.count ( ); i++ ) {

		if ( wide [ i ] == 0 )
			break;

		if ( wide [ i ] == L'\n' && ( i == 0 || wide [ i - 1 ] != L'\r' ) )
			out.push ( L'\r' );

		out.push ( wide [ i ] );

	}

	out.push ( 0 );

}