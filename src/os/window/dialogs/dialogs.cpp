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

bool os::dialog_open_files ( window* owner, const char* title, const stock::text& folder, stock::list < stock::text >& out ) {

	return dialog_pick ( owner, title, folder, "Everything Lathe imports", "*.png;*.jpg;*.jpeg;*.tga;*.bmp;*.hdr;*.ase;*.aseprite;*.psd;*.psb;*.tmx;*.tmj;*.tsx;*.tsj;*.ldtk;*.ldtkl;*.gltf;*.glb;*.obj;*.mtl;*.fbx;*.wav;*.ogg;*.ttf;*.otf;*.ttc", true, out );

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

#elif defined ( __linux__ )

bool os::dialog_supported ( ) {

	return false;

}

bool os::dialog_pick ( window* owner, const char* title, const stock::text& folder, const char* kind, const char* patterns, bool many, stock::list < stock::text >& out ) {

	out.clear ( );

	return false;

}

#endif