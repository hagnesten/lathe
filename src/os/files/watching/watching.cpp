#include "os/files/watching/watching.h"
#include "os/windows/kernel/kernel.h"
#include "os/windows/files/files.h"
#include "os/linux/files/files.h"
#include "os/time/clock/clock.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/paths/paths.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

os::folder_watch::~folder_watch ( ) {

	stop ( );

}

bool os::folder_watch::watching ( ) const {

	return state != nullptr;

}

int32_t os::folder_watch::find ( const stock::text& path ) const {

	for ( int32_t i = 0; i < pending.count ( ); i++ )
		if ( pending [ i ].event.change != watch_change::OVERFLOW && pending [ i ].event.path == path )
			return i;

	return -1;

}

void os::folder_watch::note ( watch_change change, const stock::text& path, int64_t now ) {

	int32_t at = change == watch_change::OVERFLOW ? -1 : find ( path );

	if ( at < 0 ) {

		watch_pending made;

		made.event.change = change;
		made.event.path = path;
		made.last = now;
		pending.push ( stock::move ( made ) );

		return;

	}

	watch_event& held = pending [ at ].event;

	pending [ at ].last = now;

	if ( held.change == watch_change::CREATED ) {

		if ( change == watch_change::REMOVED )
			pending.remove ( at );

	} else if ( held.change == watch_change::RENAMED ) {

		if ( change == watch_change::REMOVED ) {

			held.change = watch_change::REMOVED;
			held.path = stock::move ( held.old_path );
			held.old_path = stock::text ( );

		}

	} else if ( held.change == watch_change::REMOVED ) {

		held.change = change == watch_change::REMOVED ? watch_change::REMOVED : watch_change::CHANGED;

	} else {

		held.change = change == watch_change::REMOVED ? watch_change::REMOVED : watch_change::CHANGED;

	}

}

void os::folder_watch::note_rename ( const stock::text& from, const stock::text& to, int64_t now ) {

	int32_t at = find ( from );
	stock::text origin = from;

	if ( at >= 0 ) {

		watch_change was = pending [ at ].event.change;

		if ( was == watch_change::RENAMED )
			origin = pending [ at ].event.old_path;

		pending.remove ( at );

		if ( was == watch_change::CREATED ) {

			note ( watch_change::CREATED, to, now );

			return;

		}

	}

	if ( origin == to ) {

		note ( watch_change::CHANGED, to, now );

		return;

	}

	int32_t replaced = find ( to );

	if ( replaced >= 0 )
		pending.remove ( replaced );

	watch_pending made;

	made.event.change = watch_change::RENAMED;
	made.event.path = to;
	made.event.old_path = stock::move ( origin );
	made.last = now;
	pending.push ( stock::move ( made ) );

}

const char* os::watch_change_name ( watch_change change ) {

	const char* names [ ] = { "created", "changed", "removed", "renamed", "overflow" };
	int32_t which = static_cast < int32_t > ( change );

	return which >= 0 && which < 5 ? names [ which ] : "unknown";

}

#if defined ( _WIN32 )

os::file_error os::watch_arm ( watch_state& state ) {

	uint32_t filter = WIN32_NOTIFY_FILE_NAME | WIN32_NOTIFY_FOLDER_NAME | WIN32_NOTIFY_SIZE | WIN32_NOTIFY_LAST_WRITE;

	state.overlapped = win32_overlapped { };
	state.overlapped.event = state.event;
	state.reading = false;

	if ( !ReadDirectoryChangesW ( state.folder, state.buffer, WATCHING_BUFFER, 1, filter, nullptr, &state.overlapped, nullptr ) )
		return win32_error ( GetLastError ( ) );

	state.reading = true;

	return file_error::NONE;

}

os::file_error os::folder_watch::start ( const stock::text& path ) {

	stock::list < wchar_t > wide;

	stop ( );

	file_error bad = win32_path ( path, wide );

	if ( bad != file_error::NONE )
		return bad;

	uint32_t attributes = GetFileAttributesW ( wide.data ( ) );

	if ( attributes == WIN32_ATTRIBUTES_INVALID )
		return win32_error ( GetLastError ( ) );

	if ( ( attributes & WIN32_ATTRIBUTE_DIRECTORY ) == 0 )
		return file_error::NOT_FOLDER;

	void* folder = CreateFileW ( wide.data ( ), WIN32_FILE_LIST_DIRECTORY, WIN32_SHARE_READ | WIN32_SHARE_WRITE | WIN32_SHARE_DELETE, nullptr, WIN32_OPEN_EXISTING, WIN32_FLAG_BACKUP_SEMANTICS | WIN32_FLAG_OVERLAPPED, nullptr );

	if ( folder == WIN32_HANDLE_NONE )
		return win32_error ( GetLastError ( ) );

	state = stock::construct < watch_state > ( stock::allocate ( sizeof ( watch_state ), stock::memory_tag::FILES ) );
	state->folder = folder;
	state->event = CreateEventW ( nullptr, 1, 0, nullptr );
	state->buffer = static_cast < uint8_t* > ( stock::allocate ( WATCHING_BUFFER, stock::memory_tag::FILES ) );
	root = path;

	bad = state->event ? watch_arm ( *state ) : win32_error ( GetLastError ( ) );

	if ( bad != file_error::NONE )
		stop ( );

	return bad;

}

os::file_error os::folder_watch::poll ( stock::list < watch_event >& out ) {

	if ( !state )
		return file_error::CLOSED;

	int64_t now = clock_now ( );
	file_error failed = file_error::NONE;

	while ( state->reading ) {

		uint32_t got = 0;

		if ( !GetOverlappedResult ( state->folder, &state->overlapped, &got, 0 ) ) {

			uint32_t code = GetLastError ( );

			if ( code == WIN32_ERROR_IO_INCOMPLETE )
				break;

			state->reading = false;

			if ( code != WIN32_ERROR_NOTIFY_ENUM_DIR ) {

				failed = win32_error ( code );

				break;

			}

			got = 0;

		}

		if ( got == 0 ) {

			pending.clear ( );
			note ( watch_change::OVERFLOW, stock::text ( ), now );

		}

		uint32_t at = 0;

		while ( got > 0 && at + sizeof ( win32_notify ) <= got ) {

			win32_notify* record = reinterpret_cast < win32_notify* > ( state->buffer + at );
			stock::text name = stock::narrow ( record->name, static_cast < int32_t > ( record->name_bytes / sizeof ( wchar_t ) ) );

			for ( int32_t i = 0; i < name.size ( ); i++ )
				if ( name.letters [ i ] == '\\' )
					name.letters [ i ] = '/';

			if ( record->action == WIN32_ACTION_ADDED ) {

				note ( watch_change::CREATED, name, now );

			} else if ( record->action == WIN32_ACTION_REMOVED ) {

				note ( watch_change::REMOVED, name, now );

			} else if ( record->action == WIN32_ACTION_MODIFIED ) {

				if ( !file_is_folder ( stock::path_join ( root, name ) ) )
					note ( watch_change::CHANGED, name, now );

			} else if ( record->action == WIN32_ACTION_RENAMED_OLD ) {

				state->renamed_from = stock::move ( name );

			} else if ( record->action == WIN32_ACTION_RENAMED_NEW ) {

				if ( state->renamed_from.empty ( ) )
					note ( watch_change::CREATED, name, now );
				else
					note_rename ( state->renamed_from, name, now );

				state->renamed_from = stock::text ( );

			}

			if ( record->next == 0 )
				break;

			at += record->next;

		}

		failed = watch_arm ( *state );

		if ( failed != file_error::NONE )
			break;

	}

	for ( int32_t i = 0; i < pending.count ( ); ) {

		if ( now - pending [ i ].last >= settle ) {

			out.push ( stock::move ( pending [ i ].event ) );
			pending.remove ( i );

		} else {

			i++;

		}

	}

	return failed;

}

void os::folder_watch::stop ( ) {

	if ( state ) {

		if ( state->reading ) {

			uint32_t got = 0;

			CancelIoEx ( state->folder, &state->overlapped );
			GetOverlappedResult ( state->folder, &state->overlapped, &got, 1 );

		}

		if ( state->folder )
			CloseHandle ( state->folder );

		if ( state->event )
			CloseHandle ( state->event );

		stock::release ( state->buffer );
		stock::destruct ( state );
		stock::release ( state );

	}

	state = nullptr;
	root = stock::text ( );
	pending.clear ( );

}

#elif defined ( __linux__ )

os::file_error os::folder_watch::start ( const stock::text& path ) {

	stop ( );

	file_error bad = linux_path ( path );
	file_facts facts;

	if ( bad == file_error::NONE )
		bad = linux_look ( LINUX_AT_HERE, path.get ( ), facts );

	if ( bad != file_error::NONE )
		return bad;

	if ( !facts.folder )
		return file_error::NOT_FOLDER;

	int64_t notify = linux_call ( LINUX_CALL_INOTIFY_INIT1, LINUX_IN_NONBLOCK | LINUX_IN_CLOEXEC );

	if ( linux_failed ( notify ) )
		return linux_file_error ( notify );

	state = stock::construct < watch_state > ( stock::allocate ( sizeof ( watch_state ), stock::memory_tag::FILES ) );
	state->notify = static_cast < int32_t > ( notify );
	state->buffer = static_cast < uint8_t* > ( stock::allocate ( WATCHING_BUFFER, stock::memory_tag::FILES ) );
	root = path;

	bad = linux_watch_add ( *state, root, stock::text ( ), false, *this, clock_now ( ) );

	if ( bad != file_error::NONE )
		stop ( );

	return bad;

}

os::file_error os::folder_watch::poll ( stock::list < watch_event >& out ) {

	if ( !state )
		return file_error::CLOSED;

	int64_t now = clock_now ( );
	file_error failed = file_error::NONE;

	for ( ;; ) {

		int64_t got = linux_call ( LINUX_CALL_READ, state->notify, state->buffer, WATCHING_BUFFER );

		if ( got == -LINUX_EINTR )
			continue;

		if ( got == -LINUX_EAGAIN || got == 0 )
			break;

		if ( linux_failed ( got ) ) {

			failed = linux_file_error ( got );

			break;

		}

		for ( int64_t at = 0; at + static_cast < int64_t > ( sizeof ( linux_notify ) ) <= got; ) {

			const linux_notify* record = reinterpret_cast < const linux_notify* > ( state->buffer + at );

			linux_watch_event ( *this, *record, reinterpret_cast < const char* > ( record + 1 ), now );
			at += static_cast < int64_t > ( sizeof ( linux_notify ) ) + record->length;

		}

	}

	linux_watch_flush ( *this, now );

	for ( int32_t i = 0; i < pending.count ( ); ) {

		if ( now - pending [ i ].last >= settle ) {

			out.push ( stock::move ( pending [ i ].event ) );
			pending.remove ( i );

		} else {

			i++;

		}

	}

	return failed;

}

void os::folder_watch::stop ( ) {

	if ( state ) {

		if ( state->notify >= 0 )
			linux_call ( LINUX_CALL_CLOSE, state->notify );

		stock::release ( state->buffer );
		stock::destruct ( state );
		stock::release ( state );

	}

	state = nullptr;
	root = stock::text ( );
	pending.clear ( );

}

#endif