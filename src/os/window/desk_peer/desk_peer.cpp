#include "os/window/desk_peer/desk_peer.h"
#include "os/window/clipboard/clipboard.h"
#include "os/windows/window/window.h"
#include "os/windows/clipboard/clipboard.h"
#include "stock/strings/utf/utf.h"
#include "stock/memory/bytes/bytes.h"

#if defined ( _WIN32 )

void* os::desk_peer_window ( ) {

	return CreateWindowExW ( 0, L"STATIC", L"Lathe desk peer", 0, 0, 0, 0, 0, WIN32_HWND_MESSAGE, nullptr, GetModuleHandleW ( nullptr ), nullptr );

}

void os::desk_peer_window_close ( void* window ) {

	if ( window )
		DestroyWindow ( window );

}

void* os::desk_peer_global ( const void* data, int64_t size ) {

	void* block = GlobalAlloc ( WIN32_GMEM_MOVEABLE | WIN32_GMEM_ZEROINIT, static_cast < size_t > ( size ) );
	void* place = block ? GlobalLock ( block ) : nullptr;

	if ( !place ) {

		if ( block )
			GlobalFree ( block );

		return nullptr;

	}

	if ( data )
		stock::bytes_copy ( place, data, size );

	GlobalUnlock ( block );

	return block;

}

bool os::desk_peer_paste ( desk_pasted& out ) {

	out = desk_pasted ( );

	if ( !clipboard_open_handle ( nullptr ) )
		return false;

	out.formats = CountClipboardFormats ( );
	out.owner = clipboard_owner_process ( );

	void* wide = IsClipboardFormatAvailable ( WIN32_CF_UNICODETEXT ) ? GetClipboardData ( WIN32_CF_UNICODETEXT ) : nullptr;
	const uint16_t* units = wide ? static_cast < const uint16_t* > ( GlobalLock ( wide ) ) : nullptr;

	if ( units ) {

		int64_t most = static_cast < int64_t > ( GlobalSize ( wide ) / 2 );

		for ( int64_t i = 0; i < most && units [ i ]; i++ )
			out.units.push ( units [ i ] );

		out.wide = true;
		GlobalUnlock ( wide );

	}

	void* narrow = IsClipboardFormatAvailable ( WIN32_CF_TEXT ) ? GetClipboardData ( WIN32_CF_TEXT ) : nullptr;
	const char* bytes = narrow ? static_cast < const char* > ( GlobalLock ( narrow ) ) : nullptr;

	if ( bytes ) {

		int64_t most = static_cast < int64_t > ( GlobalSize ( narrow ) );

		for ( int64_t i = 0; i < most && bytes [ i ]; i++ )
			out.bytes.push ( bytes [ i ] );

		out.narrow = true;
		GlobalUnlock ( narrow );

	}

	void* locale = IsClipboardFormatAvailable ( WIN32_CF_LOCALE ) ? GetClipboardData ( WIN32_CF_LOCALE ) : nullptr;
	const uint32_t* number = locale && GlobalSize ( locale ) >= sizeof ( uint32_t ) ? static_cast < const uint32_t* > ( GlobalLock ( locale ) ) : nullptr;

	if ( number ) {

		out.locale = *number;
		GlobalUnlock ( locale );

	}

	out.page = clipboard_code_page ( );
	CloseClipboard ( );

	return true;

}

bool os::desk_peer_copy ( const uint16_t* units, int32_t count, const char* bytes, int32_t size, uint32_t locale ) {

	void* window = desk_peer_window ( );

	if ( !window || !clipboard_open_handle ( window ) ) {

		desk_peer_window_close ( window );

		return false;

	}

	bool fine = EmptyClipboard ( ) != 0;

	if ( fine && units ) {

		stock::list < uint16_t > whole;

		whole.add ( units, count );
		whole.push ( 0 );

		void* block = desk_peer_global ( whole.data ( ), static_cast < int64_t > ( whole.count ( ) ) * 2 );

		fine = block && SetClipboardData ( WIN32_CF_UNICODETEXT, block );

		if ( !fine && block )
			GlobalFree ( block );

	}

	if ( fine && bytes ) {

		stock::list < char > whole;

		whole.add ( bytes, size );
		whole.push ( 0 );

		void* block = desk_peer_global ( whole.data ( ), whole.count ( ) );

		fine = block && SetClipboardData ( WIN32_CF_TEXT, block );

		if ( !fine && block )
			GlobalFree ( block );

	}

	if ( fine && locale ) {

		void* block = desk_peer_global ( &locale, sizeof ( locale ) );

		fine = block && SetClipboardData ( WIN32_CF_LOCALE, block );

		if ( !fine && block )
			GlobalFree ( block );

	}

	CloseClipboard ( );
	desk_peer_window_close ( window );

	return fine;

}

bool os::desk_peer_clear ( ) {

	if ( !clipboard_open_handle ( nullptr ) )
		return false;

	bool fine = EmptyClipboard ( ) != 0;

	CloseClipboard ( );

	return fine;

}

void* os::desk_peer_drop_block ( int32_t x, int32_t y, bool non_client, const stock::list < stock::text >& paths, bool wide ) {

	stock::list < uint8_t > made;
	win32_drop_files header = { };

	header.files_offset = DESK_PEER_DROP_HEADER;
	header.point.x = x;
	header.point.y = y;
	header.non_client = non_client ? 1 : 0;
	header.wide = wide ? 1 : 0;
	made.add ( reinterpret_cast < const uint8_t* > ( &header ), DESK_PEER_DROP_HEADER );

	for ( const stock::text& path : paths ) {

		stock::list < wchar_t > units;

		stock::widen ( path.get ( ), path.size ( ), units );

		int32_t count = units.count ( ) > 0 && units.back ( ) == 0 ? units.count ( ) - 1 : units.count ( );

		if ( wide ) {

			made.add ( reinterpret_cast < const uint8_t* > ( units.data ( ) ), count * 2 );
			made.push ( 0 );
			made.push ( 0 );

			continue;

		}

		int32_t room = WideCharToMultiByte ( WIN32_CP_ACP, 0, units.data ( ), count, nullptr, 0, nullptr, nullptr );
		stock::list < char > bytes;

		bytes.resize ( room > 0 ? room : 0 );

		if ( room > 0 )
			WideCharToMultiByte ( WIN32_CP_ACP, 0, units.data ( ), count, bytes.data ( ), room, nullptr, nullptr );

		made.add ( reinterpret_cast < const uint8_t* > ( bytes.data ( ) ), bytes.count ( ) );
		made.push ( 0 );

	}

	made.push ( 0 );

	if ( wide )
		made.push ( 0 );

	return desk_peer_global ( made.data ( ), made.count ( ) );

}

bool os::desk_peer_drop ( void* window, int32_t x, int32_t y, const stock::list < stock::text >& paths, bool wide ) {

	void* block = desk_peer_drop_block ( x, y, false, paths, wide );

	if ( !block )
		return false;

	if ( PostMessageW ( window, WIN32_WM_DROPFILES, reinterpret_cast < uintptr_t > ( block ), 0 ) )
		return true;

	GlobalFree ( block );

	return false;

}

#else

bool os::desk_peer_paste ( desk_pasted& out ) {

	out = desk_pasted ( );

	return false;

}

bool os::desk_peer_copy ( const uint16_t* units, int32_t count, const char* bytes, int32_t size, uint32_t locale ) {

	return false;

}

bool os::desk_peer_clear ( ) {

	return false;

}

void* os::desk_peer_drop_block ( int32_t x, int32_t y, bool non_client, const stock::list < stock::text >& paths, bool wide ) {

	return nullptr;

}

bool os::desk_peer_drop ( void* window, int32_t x, int32_t y, const stock::list < stock::text >& paths, bool wide ) {

	return false;

}

void* os::desk_peer_window ( ) {

	return nullptr;

}

void os::desk_peer_window_close ( void* window ) {

}

void* os::desk_peer_global ( const void* data, int64_t size ) {

	return nullptr;

}

#endif