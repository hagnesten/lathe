#include "os/window/clipboard/clipboard.h"
#include "os/window/window/window.h"
#include "os/windows/window/window.h"
#include "os/windows/clipboard/clipboard.h"
#include "os/linux/window/window.h"
#include "os/linux/wayland_clipboard/wayland_clipboard.h"
#include "os/linux/wayland_primary/wayland_primary.h"
#include "os/linux/x11_selection/x11_selection.h"
#include "os/memory/pages/pages.h"
#include "os/time/clock/clock.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"

constinit os::clipboard_kept os::clipboard_now;

void os::clipboard_changed_all ( ) {

	if ( !windows_now.system )
		return;

	for ( window* each : windows_now.system->open )
		if ( each->clipboard_watched )
			event_push ( event_make ( each, event_kind::CLIPBOARD_CHANGED ) );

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

	clipboard_to_wide ( words.get ( ), words.size ( ), out );

}

void os::clipboard_to_wide ( const char* letters, int32_t size, stock::list < wchar_t >& out ) {

	stock::list < wchar_t > wide;

	stock::widen ( letters, size, wide );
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

	return clipboard_open_handle ( owner ? owner->handle : nullptr );

}

bool os::clipboard_open_handle ( void* handle ) {

	for ( int32_t i = 0; i < CLIPBOARD_TRIES; i++ ) {

		if ( OpenClipboard ( handle ) )
			return true;

		clock_rest ( CLIPBOARD_REST );

	}

	return false;

}

uint32_t os::clipboard_code_page ( ) {

	void* data = GetClipboardData ( WIN32_CF_LOCALE );
	const uint32_t* locale = data && GlobalSize ( data ) >= sizeof ( uint32_t ) ? static_cast < const uint32_t* > ( GlobalLock ( data ) ) : nullptr;
	uint32_t page = 0;

	if ( locale ) {

		uint32_t number = 0;

		if ( GetLocaleInfoW ( *locale, WIN32_LOCALE_IDEFAULTANSICODEPAGE | WIN32_LOCALE_RETURN_NUMBER, reinterpret_cast < wchar_t* > ( &number ), static_cast < int32_t > ( sizeof ( number ) / sizeof ( wchar_t ) ) ) > 0 )
			page = number;

		GlobalUnlock ( data );

	}

	return page != 0 ? page : GetACP ( );

}

stock::text os::clipboard_from_narrow ( const char* bytes, int32_t size, uint32_t code_page ) {

	if ( !bytes || size <= 0 )
		return stock::text ( );

	int32_t room = MultiByteToWideChar ( code_page, 0, bytes, size, nullptr, 0 );

	if ( room <= 0 )
		return stock::text ( );

	stock::list < wchar_t > wide;

	wide.resize ( room );
	room = MultiByteToWideChar ( code_page, 0, bytes, size, wide.data ( ), room );

	return clipboard_from_wide ( wide.data ( ), room );

}

bool os::clipboard_take_wide ( stock::text& out ) {

	void* data = GetClipboardData ( WIN32_CF_UNICODETEXT );
	const wchar_t* letters = data ? static_cast < const wchar_t* > ( GlobalLock ( data ) ) : nullptr;

	if ( !letters )
		return false;

	int64_t most = static_cast < int64_t > ( GlobalSize ( data ) / sizeof ( wchar_t ) );
	int64_t amount = 0;

	while ( amount < most && letters [ amount ] )
		amount++;

	out = clipboard_from_wide ( letters, static_cast < int32_t > ( stock::min ( amount, static_cast < int64_t > ( 0x7FFFFFFF ) ) ) );
	GlobalUnlock ( data );

	return true;

}

bool os::clipboard_take_narrow ( stock::text& out ) {

	uint32_t page = clipboard_code_page ( );
	void* data = GetClipboardData ( WIN32_CF_TEXT );
	const char* bytes = data ? static_cast < const char* > ( GlobalLock ( data ) ) : nullptr;

	if ( !bytes )
		return false;

	int64_t most = static_cast < int64_t > ( GlobalSize ( data ) );
	int64_t amount = 0;

	while ( amount < most && bytes [ amount ] )
		amount++;

	out = clipboard_from_narrow ( bytes, static_cast < int32_t > ( stock::min ( amount, static_cast < int64_t > ( 0x7FFFFFFF ) ) ), page );
	GlobalUnlock ( data );

	return true;

}

bool os::clipboard_read ( const window* owner, stock::text& out ) {

	out = stock::text ( );

	if ( clipboard_now.held && clipboard_now.owner && GetClipboardOwner ( ) == clipboard_now.owner ) {

		out = stock::text ( clipboard_now.block, static_cast < int32_t > ( clipboard_now.size ) );

		return true;

	}

	bool wide = IsClipboardFormatAvailable ( WIN32_CF_UNICODETEXT ) != 0;
	bool narrow = IsClipboardFormatAvailable ( WIN32_CF_TEXT ) != 0;

	if ( ( !wide && !narrow ) || !clipboard_open ( owner ) )
		return false;

	bool fine = ( wide && clipboard_take_wide ( out ) ) || ( narrow && clipboard_take_narrow ( out ) );

	CloseClipboard ( );

	return fine;

}

bool os::clipboard_read_narrow ( const window* owner, stock::text& out ) {

	out = stock::text ( );

	if ( !IsClipboardFormatAvailable ( WIN32_CF_TEXT ) || !clipboard_open ( owner ) )
		return false;

	bool fine = clipboard_take_narrow ( out );

	CloseClipboard ( );

	return fine;

}

void* os::clipboard_wide_block ( const char* letters, int64_t size ) {

	stock::list < wchar_t > wide;

	clipboard_to_wide ( letters, static_cast < int32_t > ( size ), wide );

	size_t bytes = static_cast < size_t > ( wide.count ( ) ) * sizeof ( wchar_t );
	void* data = GlobalAlloc ( WIN32_GMEM_MOVEABLE, bytes );
	void* place = data ? GlobalLock ( data ) : nullptr;

	if ( !place ) {

		if ( data )
			GlobalFree ( data );

		return nullptr;

	}

	stock::bytes_copy ( place, wide.data ( ), static_cast < int64_t > ( bytes ) );
	GlobalUnlock ( data );

	return data;

}

bool os::clipboard_keep_delayed ( const char* letters, int64_t size, void* owner ) {

	clipboard_let_go ( );

	int64_t page = page_size ( );
	int64_t room = ( size + 1 + page - 1 ) / page * page;
	char* block = static_cast < char* > ( pages_take ( room ) );

	if ( !block )
		return false;

	stock::bytes_copy ( block, letters, size );
	block [ size ] = 0;
	clipboard_now.owner = owner;
	clipboard_now.block = block;
	clipboard_now.size = size;
	clipboard_now.room = room;
	clipboard_now.renders = 0;
	clipboard_now.held = true;

	return true;

}

void os::clipboard_let_go ( ) {

	if ( clipboard_now.block )
		pages_give ( clipboard_now.block, clipboard_now.room );

	clipboard_now = clipboard_kept ( );

}

bool os::clipboard_write ( const window* owner, const stock::text& words ) {

	int64_t size = 0;

	while ( size < words.size ( ) && words [ static_cast < int32_t > ( size ) ] != 0 )
		size++;

	bool delay = owner && owner->handle && size >= CLIPBOARD_DELAY_SIZE;
	void* data = delay ? nullptr : clipboard_wide_block ( words.get ( ), size );

	if ( !delay && !data )
		return false;

	if ( !clipboard_open ( owner ) ) {

		if ( data )
			GlobalFree ( data );

		return false;

	}

	bool fine = EmptyClipboard ( ) != 0;

	if ( fine && delay ) {

		fine = clipboard_keep_delayed ( words.get ( ), size, owner->handle );

		if ( fine ) {

			SetClipboardData ( WIN32_CF_UNICODETEXT, nullptr );
			fine = IsClipboardFormatAvailable ( WIN32_CF_UNICODETEXT ) != 0;

		}

		if ( !fine )
			clipboard_let_go ( );

	} else if ( fine ) {

		fine = SetClipboardData ( WIN32_CF_UNICODETEXT, data ) != nullptr;

	}

	if ( !fine && data )
		GlobalFree ( data );

	CloseClipboard ( );

	return fine;

}

bool os::clipboard_delayed ( ) {

	return clipboard_now.held && clipboard_now.owner && GetClipboardOwner ( ) == clipboard_now.owner;

}

void os::clipboard_render_all ( void* handle ) {

	if ( !clipboard_now.held || !handle || handle != clipboard_now.owner )
		return;

	if ( clipboard_open_handle ( handle ) ) {

		if ( GetClipboardOwner ( ) == handle ) {

			void* data = clipboard_wide_block ( clipboard_now.block, clipboard_now.size );

			if ( data && SetClipboardData ( WIN32_CF_UNICODETEXT, data ) )
				clipboard_now.renders++;
			else if ( data )
				GlobalFree ( data );

		}

		CloseClipboard ( );

	}

	clipboard_let_go ( );

}

bool os::clipboard_message ( void* handle, uint32_t message, uintptr_t wparam, intptr_t& result ) {

	result = 0;

	if ( message == WIN32_WM_RENDERFORMAT ) {

		if ( !clipboard_now.held || handle != clipboard_now.owner )
			return false;

		if ( wparam == WIN32_CF_UNICODETEXT ) {

			void* data = clipboard_wide_block ( clipboard_now.block, clipboard_now.size );

			if ( data && SetClipboardData ( WIN32_CF_UNICODETEXT, data ) )
				clipboard_now.renders++;
			else if ( data )
				GlobalFree ( data );

		}

		return true;

	}

	if ( message == WIN32_WM_RENDERALLFORMATS ) {

		if ( !clipboard_now.held || handle != clipboard_now.owner )
			return false;

		clipboard_render_all ( handle );

		return true;

	}

	if ( message == WIN32_WM_DESTROYCLIPBOARD ) {

		if ( handle == clipboard_now.owner )
			clipboard_let_go ( );

		return true;

	}

	return false;

}

void os::clipboard_closing ( window* closing ) {

	if ( !closing || !closing->handle )
		return;

	if ( clipboard_now.held && clipboard_now.owner == closing->handle )
		clipboard_render_all ( closing->handle );

	clipboard_watch ( closing, false );

}

void os::clipboard_watch ( window* on, bool watching ) {

	if ( !on || !on->handle || on->clipboard_watched == watching )
		return;

	on->clipboard_watched = watching ? AddClipboardFormatListener ( on->handle ) != 0 : RemoveClipboardFormatListener ( on->handle ) == 0;

}

uint32_t os::clipboard_sequence ( ) {

	return GetClipboardSequenceNumber ( );

}

uint32_t os::clipboard_owner_process ( ) {

	void* owner = GetClipboardOwner ( );
	uint32_t process = 0;

	if ( owner )
		GetWindowThreadProcessId ( owner, &process );

	return process;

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

bool os::clipboard_open_handle ( void* handle ) {

	return true;

}

uint32_t os::clipboard_code_page ( ) {

	return 28591u;

}

stock::text os::clipboard_from_narrow ( const char* bytes, int32_t size, uint32_t code_page ) {

	stock::writer made;

	for ( int32_t i = 0; bytes && i < size && bytes [ i ] != 0; i++ ) {

		char letters [ 4 ] = { };

		made.add ( letters, stock::utf8_write ( static_cast < uint8_t > ( bytes [ i ] ), letters ) );

	}

	return stock::text ( made.get ( ), made.size ( ) );

}

bool os::clipboard_take_wide ( stock::text& out ) {

	return false;

}

bool os::clipboard_take_narrow ( stock::text& out ) {

	return false;

}

bool os::clipboard_read_narrow ( const window* owner, stock::text& out ) {

	out = stock::text ( );

	return false;

}

void* os::clipboard_wide_block ( const char* letters, int64_t size ) {

	return nullptr;

}

bool os::clipboard_keep_delayed ( const char* letters, int64_t size, void* owner ) {

	return false;

}

void os::clipboard_let_go ( ) {

}

bool os::clipboard_delayed ( ) {

	return false;

}

void os::clipboard_render_all ( void* handle ) {

}

bool os::clipboard_message ( void* handle, uint32_t message, uintptr_t wparam, intptr_t& result ) {

	result = 0;

	return false;

}

void os::clipboard_closing ( window* closing ) {

	clipboard_watch ( closing, false );

}

void os::clipboard_watch ( window* on, bool watching ) {

	if ( !on || on->clipboard_watched == watching )
		return;

	x11_link* link = linux_windows_now.link;

	on->clipboard_watched = watching;

	if ( link && link->clipboard != 0 )
		x11_fixes_watch ( *link, linux_window_id ( on ), link->clipboard, watching );

}

uint32_t os::clipboard_sequence ( ) {

	return 0;

}

uint32_t os::clipboard_owner_process ( ) {

	return 0;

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