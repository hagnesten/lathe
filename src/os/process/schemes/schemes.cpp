#include "os/process/schemes/schemes.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/process/environment/environment.h"
#include "stock/containers/list/list.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"

#if defined ( _WIN32 )

#include "os/windows/frame/frame.h"

bool os::schemes_write ( const stock::text& folder, const wchar_t* name, const stock::text& value ) {

	stock::list < wchar_t > wide_folder;
	stock::list < wchar_t > wide_value;
	uint32_t length = 0;

	stock::widen ( folder.get ( ), folder.size ( ), wide_folder );
	stock::widen ( value.get ( ), value.size ( ), wide_value );

	while ( wide_value [ static_cast < int32_t > ( length ) ] )
		length++;

	return RegSetKeyValueW ( WIN32_HKEY_CURRENT_USER, wide_folder.data ( ), name, WIN32_REG_SZ, wide_value.data ( ), ( length + 1 ) * static_cast < uint32_t > ( sizeof ( wchar_t ) ) ) == 0;

}

bool os::schemes_register ( const char* scheme, const char* command, stock::text& why ) {

	stock::text program;
	stock::text folder = stock::writer ( ).add ( "Software\\Classes\\" ).add ( scheme ).take ( );

	why = stock::text ( "cannot write to this account's part of the registry" );

	if ( program_path ( program ) != file_error::NONE )
		return false;

	stock::text line = stock::writer ( ).letter ( '"' ).add ( program ).add ( "\" " ).add ( command ).add ( " \"%1\"" ).take ( );

	return schemes_write ( folder, nullptr, stock::writer ( ).add ( "URL:" ).add ( scheme ).take ( ) ) && schemes_write ( folder, L"URL Protocol", stock::text ( ) ) && schemes_write ( stock::writer ( ).add ( folder ).add ( "\\shell\\open\\command" ).take ( ), nullptr, line );

}

#else

bool os::schemes_register ( const char* scheme, const char* command, stock::text& why ) {

	stock::text program;
	stock::text home;
	stock::text folder;
	stock::writer out;

	why = stock::text ( "cannot write to the folder of this account's programs" );

	if ( program_path ( program ) != file_error::NONE || program.find ( "\"" ) >= 0 || program.find ( "\\" ) >= 0 )
		return false;

	if ( environment_get ( "XDG_DATA_HOME", folder ) && !folder.empty ( ) )
		folder = stock::path_join ( folder, "applications" );
	else if ( environment_get ( "HOME", home ) && !home.empty ( ) )
		folder = stock::path_join ( home, ".local/share/applications" );
	else
		return false;

	out.add ( "[Desktop Entry]\nType=Application\nName=Lathe\nNoDisplay=true\nExec=\"" ).add ( program ).add ( "\" " ).add ( command ).add ( " %u\nMimeType=x-scheme-handler/" ).add ( scheme ).add ( ";\n" );

	stock::text path = stock::path_join ( folder, stock::writer ( ).add ( scheme ).add ( "-links.desktop" ).take ( ) );

	return folder_ready ( folder ) && file_replace ( path, out.get ( ), out.size ( ) ) == file_error::NONE;

}

#endif