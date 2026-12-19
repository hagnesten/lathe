#include "os/window/clipboard/clipboard.h"
#include "os/window/window/window.h"
#include "os/windows/window/window.h"
#include "os/linux/window/window.h"
#include "os/linux/wayland_clipboard/wayland_clipboard.h"
#include "os/linux/wayland_primary/wayland_primary.h"
#include "os/linux/x11_selection/x11_selection.h"
#include "os/time/clock/clock.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/bytes/bytes.h"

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

#if defined ( _WIN32 )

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

bool os::clipboard_select ( const window* owner, const stock::text& words ) {

	return false;

}

bool os::clipboard_read_selection ( const window* owner, stock::text& out ) {

	out = stock::text ( );

	return false;

}

#elif defined ( __linux__ )

constinit os::linux_clipboard os::linux_clipboard_now;

constinit os::linux_clipboard os::linux_primary_now;

bool os::clipboard_open ( const window* owner ) {

	return true;

}

bool os::clipboard_read ( const window* owner, stock::text& out ) {

	x11_link* link = linux_windows_now.link;
	wayland_link* wayland = linux_windows_now.wayland;

	out = stock::text ( );

	if ( wayland && !wayland_clipboard_held ( *wayland ) )
		return wayland_clipboard_read ( *wayland, out );

	if ( link && owner && link->clipboard != 0 ) {

		uint32_t holder = x11_selection_owner ( *link, link->clipboard );

		if ( holder != 0 && !window_from_handle ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( holder ) ) ) )
			return x11_selection_fetch ( *link, linux_window_id ( owner ), link->clipboard, out );

	}

	stock::spin_hold hold ( linux_clipboard_now.lock );

	if ( !linux_clipboard_now.held )
		return false;

	out = stock::text ( linux_clipboard_now.block, static_cast < int32_t > ( linux_clipboard_now.size ) );

	return true;

}

bool os::clipboard_read_selection ( const window* owner, stock::text& out ) {

	x11_link* link = linux_windows_now.link;
	wayland_link* wayland = linux_windows_now.wayland;

	out = stock::text ( );

	if ( wayland && !wayland_primary_held ( *wayland ) )
		return wayland_primary_read ( *wayland, out );

	if ( link && owner ) {

		uint32_t holder = x11_selection_owner ( *link, X11_ATOM_PRIMARY );

		if ( holder == 0 )
			return false;

		if ( !window_from_handle ( reinterpret_cast < void* > ( static_cast < uintptr_t > ( holder ) ) ) )
			return x11_selection_fetch ( *link, linux_window_id ( owner ), X11_ATOM_PRIMARY, out );

	}

	stock::spin_hold hold ( linux_primary_now.lock );

	if ( !linux_primary_now.held )
		return false;

	out = stock::text ( linux_primary_now.block, static_cast < int32_t > ( linux_primary_now.size ) );

	return true;

}

void os::linux_clipboard_answer ( x11_link& link, const uint8_t* event ) {

	linux_clipboard& store = x11_read32 ( event + 16 ) == X11_ATOM_PRIMARY ? linux_primary_now : linux_clipboard_now;
	stock::spin_hold hold ( store.lock );
	bool held = store.held && x11_read32 ( event + 8 ) == store.owner;

	x11_selection_answer ( link, event, held ? store.block : nullptr, held ? store.size : 0 );

}

void os::linux_clipboard_lost ( x11_link& link, const uint8_t* event ) {

	uint32_t window = x11_read32 ( event + 8 );
	uint32_t selection = x11_read32 ( event + 12 );
	linux_clipboard* store = selection == X11_ATOM_PRIMARY ? &linux_primary_now : selection == link.clipboard ? &linux_clipboard_now : nullptr;

	if ( !store || x11_selection_owner ( link, selection ) == window )
		return;

	stock::spin_hold hold ( store->lock );

	if ( window == store->owner )
		store->owner = 0;

}

bool os::clipboard_write ( const window* owner, const stock::text& words ) {

	if ( !linux_clipboard_keep ( linux_clipboard_now, words ) )
		return false;

	if ( linux_windows_now.wayland ) {

		wayland_clipboard_write ( *linux_windows_now.wayland );

		return true;

	}

	x11_link* link = linux_windows_now.link;

	if ( link && link->clipboard != 0 )
		linux_selection_own ( owner, linux_clipboard_now, link->clipboard );

	return true;

}

bool os::clipboard_select ( const window* owner, const stock::text& words ) {

	if ( !linux_clipboard_keep ( linux_primary_now, words ) )
		return false;

	if ( linux_windows_now.wayland ) {

		wayland_primary_write ( *linux_windows_now.wayland );

		return true;

	}

	linux_selection_own ( owner, linux_primary_now, X11_ATOM_PRIMARY );

	return true;

}

void os::linux_selection_own ( const window* owner, linux_clipboard& store, uint32_t selection ) {

	x11_link* link = linux_windows_now.link;

	if ( !link || !owner )
		return;

	uint32_t id = linux_window_id ( owner );

	x11_selection_own ( *link, id, selection );

	stock::spin_hold hold ( store.lock );

	store.owner = id;

}

bool os::linux_clipboard_keep ( linux_clipboard& store, const stock::text& words ) {

	stock::spin_hold hold ( store.lock );
	linux_clipboard& now = store;
	int64_t size = 0;

	while ( size < words.size ( ) && words [ static_cast < int32_t > ( size ) ] != 0 )
		size++;

	if ( size + 1 > now.room ) {

		int64_t room = ( size + 1 + 4095 ) & ~4095ll;
		char* block = static_cast < char* > ( linux_map ( nullptr, room, LINUX_PROT_READ | LINUX_PROT_WRITE, LINUX_MAP_PRIVATE | LINUX_MAP_ANONYMOUS, -1, 0 ) );

		if ( !block )
			return false;

		if ( now.block )
			linux_call ( LINUX_CALL_MUNMAP, now.block, now.room );

		now.block = block;
		now.room = room;

	}

	stock::bytes_copy ( now.block, words.get ( ), size );
	now.block [ size ] = 0;
	now.size = size;
	now.held = true;

	return true;

}

#endif