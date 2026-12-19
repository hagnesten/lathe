#include "os/window/private_desk/private_desk.h"
#include "os/windows/station/station.h"
#include "os/windows/kernel/kernel.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/writer/writer.h"
#include "stock/containers/list/list.h"

#if defined ( _WIN32 )

bool os::private_desk_enter ( private_desk& made, stock::text& why ) {

	stock::writer name;
	stock::writer own;
	stock::list < wchar_t > named;

	made = private_desk ( );
	made.old_station = GetProcessWindowStation ( );
	made.old_desktop = GetThreadDesktop ( GetCurrentThreadId ( ) );
	own.add ( "lathe-" ).number ( GetCurrentProcessId ( ) );
	stock::widen ( own.get ( ), own.size ( ), named );
	made.station = CreateWindowStationW ( named.data ( ), 0, WIN32_WINSTA_ALL_ACCESS, nullptr );

	if ( !made.station )
		made.station = CreateWindowStationW ( nullptr, 0, WIN32_WINSTA_ALL_ACCESS, nullptr );

	if ( !made.station ) {

		why = stock::text ( "a window station of its own could not be made" );

		return false;

	}

	if ( !SetProcessWindowStation ( made.station ) ) {

		CloseWindowStation ( made.station );
		made = private_desk ( );
		why = stock::text ( "the program could not move into its own window station" );

		return false;

	}

	stock::writer desk;
	stock::list < wchar_t > wide;

	desk.add ( "lathe-" ).number ( GetCurrentProcessId ( ) );
	stock::widen ( desk.get ( ), desk.size ( ), wide );
	made.desktop = CreateDesktopW ( wide.data ( ), nullptr, nullptr, 0, WIN32_GENERIC_ALL, nullptr );

	if ( !made.desktop || !SetThreadDesktop ( made.desktop ) ) {

		why = stock::text ( made.desktop ? "the thread could not move onto the private desktop, it already has windows" : "a desktop in the private window station could not be made" );
		SetProcessWindowStation ( made.old_station );

		if ( made.desktop )
			CloseDesktop ( made.desktop );

		CloseWindowStation ( made.station );
		made = private_desk ( );

		return false;

	}

	name.add ( private_desk_object_name ( made.station ) ).letter ( '\\' ).add ( desk.get ( ), desk.size ( ) );
	made.name = stock::text ( name.get ( ), name.size ( ) );

	return true;

}

void os::private_desk_leave ( private_desk& made ) {

	if ( !made.station )
		return;

	if ( made.old_desktop )
		SetThreadDesktop ( made.old_desktop );

	if ( made.old_station )
		SetProcessWindowStation ( made.old_station );

	if ( made.desktop )
		CloseDesktop ( made.desktop );

	CloseWindowStation ( made.station );
	made = private_desk ( );

}

stock::text os::private_desk_object_name ( void* object ) {

	wchar_t letters [ PRIVATE_DESK_NAME_ROOM ] = { };
	uint32_t needed = 0;

	if ( !object || !GetUserObjectInformationW ( object, WIN32_UOI_NAME, letters, sizeof ( letters ) - sizeof ( wchar_t ), &needed ) )
		return stock::text ( );

	int32_t size = 0;

	while ( size < PRIVATE_DESK_NAME_ROOM && letters [ size ] )
		size++;

	return stock::narrow ( letters, size );

}

bool os::private_desk_current ( stock::text& out ) {

	stock::text station = private_desk_object_name ( GetProcessWindowStation ( ) );
	stock::text desktop = private_desk_object_name ( GetThreadDesktop ( GetCurrentThreadId ( ) ) );

	out = stock::text ( stock::writer ( ).add ( station ).letter ( '\\' ).add ( desktop ).get ( ) );

	return !station.empty ( ) && !desktop.empty ( );

}

#else

bool os::private_desk_enter ( private_desk& made, stock::text& why ) {

	made = private_desk ( );
	why = stock::text ( "window stations, each with its own clipboard, are Windows'" );

	return false;

}

void os::private_desk_leave ( private_desk& made ) {

	made = private_desk ( );

}

stock::text os::private_desk_object_name ( void* object ) {

	return stock::text ( );

}

bool os::private_desk_current ( stock::text& out ) {

	out = stock::text ( );

	return false;

}

#endif