#include "os/window/dialogs/dialogs.h"
#include "os/window/window/window.h"
#include "os/windows/kernel/kernel.h"
#include "os/windows/dialogs/dialogs.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/paths/paths.h"

void os::dialog_split_files ( const wchar_t* letters, int32_t size, stock::list < stock::text >& out ) {

	stock::list < stock::text > parts;
	int32_t from = 0;

	out.clear ( );

	if ( !letters || size <= 0 )
		return;

	for ( int32_t at = 0; at <= size; at++ ) {

		if ( at < size && letters [ at ] != 0 )
			continue;

		if ( at == from )
			break;

		parts.push ( stock::narrow ( letters + from, at - from ) );
		from = at + 1;

	}

	if ( parts.count ( ) == 1 ) {

		out.push ( parts [ 0 ] );

		return;

	}

	for ( int32_t i = 1; i < parts.count ( ); i++ )
		out.push ( stock::path_join ( parts [ 0 ], parts [ i ] ) );

}

void os::dialog_filter ( const char* kind, const char* patterns, stock::list < wchar_t >& out ) {

	bool given = kind && patterns && kind [ 0 ] && patterns [ 0 ];
	const char* parts [ 4 ] = { kind, patterns, "All files", "*.*" };

	out.clear ( );

	for ( int32_t i = given ? 0 : 2; i < 4; i++ ) {

		stock::text one ( parts [ i ] );
		stock::list < wchar_t > wide;

		stock::widen ( one.get ( ), one.size ( ), wide );
		out.add ( wide.data ( ), wide.count ( ) );
		out.push ( 0 );

	}

	out.push ( 0 );

}

#if defined ( _WIN32 )

bool os::dialog_supported ( ) {

	return true;

}

bool os::dialog_pick ( window* owner, const char* title, const stock::text& folder, const char* kind, const char* patterns, bool many, stock::list < stock::text >& out ) {

	void* library = LoadLibraryW ( L"comdlg32.dll" );
	int32_t ( __stdcall* open ) ( win32_open_file* ) = library ? reinterpret_cast < int32_t ( __stdcall* ) ( win32_open_file* ) > ( GetProcAddress ( library, "GetOpenFileNameW" ) ) : nullptr;
	stock::list < wchar_t > letters;
	stock::list < wchar_t > start;
	stock::list < wchar_t > named;
	stock::list < wchar_t > filter;
	win32_open_file asked;

	out.clear ( );

	if ( !open )
		return false;

	letters.resize ( WIN32_DIALOG_LETTERS );

	for ( int32_t i = 0; i < letters.count ( ); i++ )
		letters [ i ] = 0;

	stock::widen ( folder.get ( ), folder.size ( ), start );
	start.push ( 0 );
	stock::text heading ( title ? title : "" );

	stock::widen ( heading.get ( ), heading.size ( ), named );
	named.push ( 0 );
	dialog_filter ( kind, patterns, filter );

	for ( int32_t i = 0; i < start.count ( ); i++ )
		if ( start [ i ] == L'/' )
			start [ i ] = L'\\';

	asked.size = sizeof ( win32_open_file );
	asked.owner = owner ? owner->handle : nullptr;
	asked.filter = filter.data ( );
	asked.filter_index = 1;
	asked.file = letters.data ( );
	asked.file_most = static_cast < uint32_t > ( letters.count ( ) );
	asked.folder = folder.empty ( ) ? nullptr : start.data ( );
	asked.title = named.data ( );
	asked.flags = WIN32_OFN_EXPLORER | WIN32_OFN_FILEMUSTEXIST | WIN32_OFN_PATHMUSTEXIST | WIN32_OFN_NOCHANGEDIR | WIN32_OFN_DONTADDTORECENT | ( many ? WIN32_OFN_ALLOWMULTISELECT : 0u );

	if ( !open ( &asked ) )
		return false;

	dialog_split_files ( letters.data ( ), letters.count ( ), out );

	return !out.empty ( );

}

bool os::dialog_shell ( win32_shell_calls& out ) {

	void* com = LoadLibraryW ( L"ole32.dll" );
	void* shell = LoadLibraryW ( L"shell32.dll" );

	if ( !com || !shell )
		return false;

	out.begin = reinterpret_cast < decltype ( out.begin ) > ( GetProcAddress ( com, "CoInitializeEx" ) );
	out.end = reinterpret_cast < decltype ( out.end ) > ( GetProcAddress ( com, "CoUninitialize" ) );
	out.make = reinterpret_cast < decltype ( out.make ) > ( GetProcAddress ( com, "CoCreateInstance" ) );
	out.free = reinterpret_cast < decltype ( out.free ) > ( GetProcAddress ( com, "CoTaskMemFree" ) );
	out.item = reinterpret_cast < decltype ( out.item ) > ( GetProcAddress ( shell, "SHCreateItemFromParsingName" ) );

	return out.begin && out.end && out.make && out.free && out.item;

}

os::win32_folder_dialog* os::dialog_folder_make ( const win32_shell_calls& shell, const char* title, const stock::text& folder ) {

	const win32_shell_name dialog_type { 0xdc1c5a9c, 0xe88a, 0x4dde, { 0xa5, 0xa1, 0x60, 0xf8, 0x2a, 0x20, 0xae, 0xf7 } };
	const win32_shell_name dialog_wanted { 0xd57c7288, 0xd4ad, 0x4768, { 0xbe, 0x02, 0x9d, 0x96, 0x95, 0x32, 0xd9, 0x60 } };
	const win32_shell_name item_wanted { 0x43826d1e, 0xe718, 0x42ee, { 0xbc, 0x55, 0xa1, 0xe2, 0x61, 0xc3, 0x7b, 0xfe } };
	void* made = nullptr;
	void* start = nullptr;
	stock::text heading ( title ? title : "" );
	stock::list < wchar_t > wide;

	if ( shell.make ( &dialog_type, nullptr, WIN32_IN_PROCESS, &dialog_wanted, &made ) < 0 || !made )
		return nullptr;

	win32_folder_dialog* dialog = static_cast < win32_folder_dialog* > ( made );

	stock::widen ( heading.get ( ), heading.size ( ), wide );
	wide.push ( 0 );
	dialog->calls->set_title ( dialog, wide.data ( ) );

	if ( dialog->calls->set_options ( dialog, WIN32_FOLDER_OPTIONS ) < 0 ) {

		dialog->calls->release ( dialog );

		return nullptr;

	}

	wide.clear ( );
	stock::widen ( folder.get ( ), folder.size ( ), wide );
	wide.push ( 0 );

	for ( wchar_t& letter : wide )
		if ( letter == L'/' )
			letter = L'\\';

	if ( !folder.empty ( ) && shell.item ( wide.data ( ), nullptr, &item_wanted, &start ) >= 0 && start ) {

		win32_shell_item* item = static_cast < win32_shell_item* > ( start );

		dialog->calls->set_folder ( dialog, item );
		item->calls->release ( item );

	}

	return dialog;

}

bool os::dialog_pick_folder ( window* owner, const char* title, const stock::text& folder, stock::text& out ) {

	win32_shell_calls shell;

	out = stock::text ( );

	if ( !dialog_shell ( shell ) )
		return false;

	bool begun = shell.begin ( nullptr, WIN32_APARTMENT ) >= 0;
	win32_folder_dialog* dialog = dialog_folder_make ( shell, title, folder );
	win32_shell_item* picked = nullptr;
	wchar_t* path = nullptr;

	if ( dialog && dialog->calls->show ( dialog, owner ? owner->handle : nullptr ) >= 0 && dialog->calls->result ( dialog, &picked ) >= 0 && picked ) {

		if ( picked->calls->name ( picked, WIN32_ITEM_FILE_PATH, &path ) >= 0 && path ) {

			int32_t length = 0;

			while ( path [ length ] )
				length++;

			out = stock::path_normalize ( stock::narrow ( path, length ) );
			shell.free ( path );

		}

		picked->calls->release ( picked );

	}

	if ( dialog )
		dialog->calls->release ( dialog );

	if ( begun )
		shell.end ( );

	return !out.empty ( );

}

void os::dialog_tell ( const stock::text& title, const stock::text& words ) {

	void* library = LoadLibraryW ( L"user32.dll" );
	int32_t ( __stdcall* show ) ( void*, const wchar_t*, const wchar_t*, uint32_t ) = library ? reinterpret_cast < int32_t ( __stdcall* ) ( void*, const wchar_t*, const wchar_t*, uint32_t ) > ( GetProcAddress ( library, "MessageBoxW" ) ) : nullptr;
	stock::list < wchar_t > heading;
	stock::list < wchar_t > body;

	if ( !show )
		return;

	stock::widen ( title.get ( ), title.size ( ), heading );
	heading.push ( 0 );
	stock::widen ( words.get ( ), words.size ( ), body );
	body.push ( 0 );
	show ( nullptr, body.data ( ), heading.data ( ), WIN32_MESSAGE_ERROR | WIN32_MESSAGE_IN_FRONT );

}

#elif defined ( __linux__ )

bool os::dialog_supported ( ) {

	return false;

}

bool os::dialog_pick ( window* owner, const char* title, const stock::text& folder, const char* kind, const char* patterns, bool many, stock::list < stock::text >& out ) {

	out.clear ( );

	return false;

}

bool os::dialog_pick_folder ( window* owner, const char* title, const stock::text& folder, stock::text& out ) {

	out = stock::text ( );

	return false;

}

void os::dialog_tell ( const stock::text& title, const stock::text& words ) {

	( void ) title;
	( void ) words;

}

#endif