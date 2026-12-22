#include "os/linux/files/files.h"
#include "stock/strings/utf/utf.h"
#include "stock/strings/paths/paths.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/essentials/basics/basics.h"

#if defined ( __linux__ )

os::file_error os::linux_file_error ( int64_t result ) {

	int32_t code = linux_error ( result );

	if ( code == 0 )
		return file_error::NONE;

	if ( code == LINUX_ENOENT || code == LINUX_ENOTDIR || code == LINUX_ENXIO || code == LINUX_ENODEV )
		return file_error::NOT_FOUND;

	if ( code == LINUX_EACCES || code == LINUX_EPERM || code == LINUX_EROFS )
		return file_error::DENIED;

	if ( code == LINUX_EEXIST )
		return file_error::EXISTS;

	if ( code == LINUX_EBUSY || code == LINUX_ETXTBSY || code == LINUX_EAGAIN )
		return file_error::BUSY;

	if ( code == LINUX_ENOSPC || code == LINUX_EDQUOT || code == LINUX_EFBIG )
		return file_error::FULL;

	if ( code == LINUX_EISDIR )
		return file_error::NOT_FILE;

	if ( code == LINUX_ENOTEMPTY )
		return file_error::NOT_EMPTY;

	if ( code == LINUX_ENAMETOOLONG || code == LINUX_ELOOP )
		return file_error::BAD_PATH;

	if ( code == LINUX_EINVAL || code == LINUX_ESPIPE || code == LINUX_EOVERFLOW )
		return file_error::BAD_REQUEST;

	if ( code == LINUX_EBADF )
		return file_error::CLOSED;

	if ( code == LINUX_ECANCELED )
		return file_error::CANCELED;

	if ( code == LINUX_ENOMEM )
		return file_error::NO_MEMORY;

	return file_error::FAILED;

}

os::file_error os::linux_path ( const stock::text& path ) {

	if ( path.empty ( ) || !stock::utf8_valid ( path.get ( ), path.size ( ) ) )
		return file_error::BAD_PATH;

	for ( int32_t i = 0; i < path.size ( ); i++ ) {

		uint8_t letter = static_cast < uint8_t > ( path [ i ] );

		if ( letter < 32 || letter == '*' || letter == '?' || letter == '<' || letter == '>' || letter == '|' || letter == '"' )
			return file_error::BAD_PATH;

	}

	return file_error::NONE;

}

int64_t os::linux_stamp ( const linux_time& stamp ) {

	return linux_nanoseconds ( stamp );

}

void os::linux_move_on ( int64_t made, const linux_file_facts& old ) {

	linux_file_facts now = { };

	if ( linux_failed ( linux_call ( LINUX_CALL_NEWFSTATAT, made, "", &now, LINUX_AT_EMPTY_PATH ) ) )
		return;

	int64_t next = linux_stamp ( old.modified ) + 1;
	int64_t behind = next - linux_stamp ( now.modified );

	if ( behind <= 0 || behind > FILES_TICK_MOST )
		return;

	linux_time times [ 2 ] = { now.accessed, { next / 1000000000, next % 1000000000 } };

	linux_call ( LINUX_CALL_UTIMENSAT, made, nullptr, times, 0 );

}

os::file_error os::linux_share_take ( int32_t file, uint32_t access, uint32_t share ) {

	for ( int32_t kind = 0; kind < LINUX_SHARE_KINDS; kind++ ) {

		uint32_t bit = 1u << kind;

		if ( ( access & bit ) && linux_share_held ( file, LINUX_SHARE_KINDS + kind ) )
			return file_error::BUSY;

		if ( !( share & bit ) && linux_share_held ( file, kind ) )
			return file_error::BUSY;

	}

	for ( int32_t kind = 0; kind < LINUX_SHARE_KINDS * 2; kind++ ) {

		uint32_t bit = 1u << ( kind % LINUX_SHARE_KINDS );
		bool wanted = kind < LINUX_SHARE_KINDS ? ( access & bit ) != 0 : ( share & bit ) == 0;
		linux_range_lock taken;

		if ( !wanted )
			continue;

		taken.kind = LINUX_RANGE_READ;
		taken.start = LINUX_SHARE_BASE + kind;
		taken.length = 1;
		linux_call ( LINUX_CALL_FCNTL, file, LINUX_F_OFD_SETLK, &taken );

	}

	return file_error::NONE;

}

bool os::linux_share_held ( int32_t file, int32_t slot ) {

	linux_range_lock probe;

	probe.kind = LINUX_RANGE_WRITE;
	probe.start = LINUX_SHARE_BASE + slot;
	probe.length = 1;

	if ( linux_failed ( linux_call ( LINUX_CALL_FCNTL, file, LINUX_F_OFD_GETLK, &probe ) ) )
		return false;

	return probe.kind != LINUX_RANGE_NONE;

}

bool os::linux_share_busy ( const char* path, uint32_t access ) {

	int64_t opened = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path, LINUX_O_RDONLY | LINUX_O_CLOEXEC | LINUX_O_NONBLOCK | LINUX_O_NOCTTY, 0 );
	bool busy = false;

	if ( linux_failed ( opened ) )
		return false;

	for ( int32_t kind = 0; kind < LINUX_SHARE_KINDS && !busy; kind++ )
		if ( access & ( 1u << kind ) )
			busy = linux_share_held ( static_cast < int32_t > ( opened ), LINUX_SHARE_KINDS + kind );

	linux_call ( LINUX_CALL_CLOSE, opened );

	return busy;

}

uint32_t os::linux_share_of ( file_mode mode, file_share share ) {

	if ( share == file_share::ALL || ( share == file_share::USUAL && mode == file_mode::READ ) )
		return LINUX_SHARE_ALL;

	return share == file_share::NONE ? 0u : LINUX_SHARE_READ;

}

os::file_error os::linux_look ( int32_t folder, const char* path, file_facts& out ) {

	linux_file_facts facts = { };
	int64_t result = linux_call ( LINUX_CALL_NEWFSTATAT, folder, path, &facts, LINUX_AT_SYMLINK_NOFOLLOW );

	out = file_facts ( );

	if ( linux_failed ( result ) )
		return linux_file_error ( result );

	if ( ( facts.mode & LINUX_S_IFMT ) == LINUX_S_IFLNK ) {

		linux_file_facts target = { };

		out.link = true;

		if ( !linux_failed ( linux_call ( LINUX_CALL_NEWFSTATAT, folder, path, &target, 0 ) ) )
			facts = target;

	}

	out.folder = ( facts.mode & LINUX_S_IFMT ) == LINUX_S_IFDIR;
	out.size = out.folder ? 0 : facts.size;
	out.modified = linux_stamp ( facts.modified );

	return file_error::NONE;

}

int32_t os::linux_folder_open ( const char* path, file_error& bad ) {

	int64_t opened = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path, LINUX_O_RDONLY | LINUX_O_DIRECTORY | LINUX_O_CLOEXEC, 0 );

	bad = file_error::NONE;

	if ( !linux_failed ( opened ) )
		return static_cast < int32_t > ( opened );

	bad = opened == -LINUX_ENOTDIR ? file_error::NOT_FOLDER : linux_file_error ( opened );

	if ( opened == -LINUX_ENOTDIR ) {

		linux_file_facts facts = { };

		if ( linux_failed ( linux_call ( LINUX_CALL_NEWFSTATAT, LINUX_AT_HERE, path, &facts, 0 ) ) )
			bad = file_error::NOT_FOUND;

	}

	return -1;

}

os::file_error os::linux_folder_scan ( int32_t folder, stock::list < stock::text >& names ) {

	uint8_t* buffer = static_cast < uint8_t* > ( stock::allocate ( LINUX_FOLDER_BUFFER, stock::memory_tag::FILES ) );
	file_error bad = file_error::NONE;

	names.clear ( );

	for ( ;; ) {

		int64_t got = linux_call ( LINUX_CALL_GETDENTS64, folder, buffer, LINUX_FOLDER_BUFFER );

		if ( got == -LINUX_EINTR )
			continue;

		if ( got <= 0 ) {

			bad = got < 0 ? linux_file_error ( got ) : file_error::NONE;

			break;

		}

		for ( int64_t at = 0; at < got; ) {

			const linux_folder_record* record = reinterpret_cast < const linux_folder_record* > ( buffer + at );
			const char* name = record->name;
			bool dots = name [ 0 ] == '.' && ( name [ 1 ] == 0 || ( name [ 1 ] == '.' && name [ 2 ] == 0 ) );

			if ( !dots )
				names.push ( stock::text ( name ) );

			at += record->length;

		}

	}

	stock::release ( buffer );

	return bad;

}

os::file_error os::linux_watch_add ( watch_state& state, const stock::text& root, const stock::text& relative, bool note_inside, folder_watch& watch, int64_t now ) {

	stock::text full = relative.empty ( ) ? root : stock::path_join ( root, relative );
	uint32_t mask = LINUX_IN_CREATE | LINUX_IN_DELETE | LINUX_IN_MODIFY | LINUX_IN_CLOSE_WRITE | LINUX_IN_MOVED_FROM | LINUX_IN_MOVED_TO | LINUX_IN_ONLYDIR | LINUX_IN_EXCL_UNLINK;
	int64_t added = linux_call ( LINUX_CALL_INOTIFY_ADD_WATCH, state.notify, full.get ( ), mask );

	if ( linux_failed ( added ) )
		return relative.empty ( ) ? linux_file_error ( added ) : file_error::NONE;

	state.folders.set ( static_cast < int32_t > ( added ), relative );

	file_error bad = file_error::NONE;
	int32_t folder = linux_folder_open ( full.get ( ), bad );
	stock::list < stock::text > names;

	if ( folder < 0 )
		return relative.empty ( ) ? bad : file_error::NONE;

	linux_folder_scan ( folder, names );

	for ( stock::text& name : names ) {

		stock::text inner = relative.empty ( ) ? name : stock::path_join ( relative, name );
		file_facts facts;

		if ( linux_look ( folder, name.get ( ), facts ) != file_error::NONE )
			continue;

		bool fresh = state.known.add ( inner );

		if ( note_inside && fresh )
			watch.note ( watch_change::CREATED, inner, now );

		if ( facts.folder && !facts.link )
			linux_watch_add ( state, root, inner, note_inside, watch, now );

	}

	linux_call ( LINUX_CALL_CLOSE, folder );

	return file_error::NONE;

}

void os::linux_watch_moved ( watch_state& state, const stock::text& from, const stock::text& to ) {

	stock::list < stock::text > renamed;

	for ( int32_t i = 0; i < state.folders.count ( ); i++ ) {

		stock::text& folder = state.folders.values [ i ];

		if ( folder == from )
			folder = to;
		else if ( linux_inside ( folder, from ) )
			folder = stock::path_join ( to, folder.get ( ) + from.size ( ) + 1 );

	}

	for ( const stock::text& known : state.known.members ( ) )
		if ( linux_inside ( known, from ) )
			renamed.push ( known );

	for ( const stock::text& old : renamed ) {

		state.known.remove ( old );
		state.known.add ( stock::path_join ( to, old.get ( ) + from.size ( ) + 1 ) );

	}

}

void os::linux_watch_event ( folder_watch& watch, const linux_notify& record, const char* name, int64_t now ) {

	watch_state& state = *watch.state;

	if ( record.mask & LINUX_IN_Q_OVERFLOW ) {

		watch.pending.clear ( );
		watch.note ( watch_change::OVERFLOW, stock::text ( ), now );

		return;

	}

	if ( record.mask & LINUX_IN_IGNORED ) {

		state.folders.remove ( record.watch );

		return;

	}

	const stock::text* folder = state.folders.find ( record.watch );

	if ( !folder || record.length == 0 || !name [ 0 ] )
		return;

	stock::text path = folder->empty ( ) ? stock::text ( name ) : stock::path_join ( *folder, name );
	bool is_folder = ( record.mask & LINUX_IN_ISDIR ) != 0;
	bool paired = ( record.mask & LINUX_IN_MOVED_TO ) != 0 && state.moved_waiting && record.cookie == state.moved_cookie;

	if ( state.moved_waiting && !paired )
		linux_watch_flush ( watch, now );

	if ( record.mask & LINUX_IN_CREATE ) {

		state.known.add ( path );
		watch.note ( watch_change::CREATED, path, now );

		if ( is_folder )
			linux_watch_add ( state, watch.root, path, true, watch, now );

	} else if ( record.mask & LINUX_IN_DELETE ) {

		state.known.remove ( path );
		watch.note ( watch_change::REMOVED, path, now );

	} else if ( record.mask & ( LINUX_IN_MODIFY | LINUX_IN_CLOSE_WRITE ) ) {

		if ( !is_folder )
			watch.note ( watch_change::CHANGED, path, now );

	} else if ( record.mask & LINUX_IN_MOVED_FROM ) {

		state.moved_from = path;
		state.moved_cookie = record.cookie;
		state.moved_folder = is_folder;
		state.moved_waiting = true;

	} else if ( record.mask & LINUX_IN_MOVED_TO ) {

		if ( state.known.has ( path ) )
			watch.note ( watch_change::REMOVED, path, now );

		if ( paired ) {

			watch.note_rename ( state.moved_from, path, now );
			state.known.remove ( state.moved_from );
			state.known.add ( path );

			if ( is_folder )
				linux_watch_moved ( state, state.moved_from, path );

			state.moved_waiting = false;
			state.moved_from = stock::text ( );

		} else {

			state.known.add ( path );
			watch.note ( watch_change::CREATED, path, now );

			if ( is_folder )
				linux_watch_add ( state, watch.root, path, true, watch, now );

		}

	}

}

void os::linux_watch_flush ( folder_watch& watch, int64_t now ) {

	watch_state& state = *watch.state;
	stock::list < stock::text > gone;

	if ( !state.moved_waiting )
		return;

	watch.note ( watch_change::REMOVED, state.moved_from, now );
	state.known.remove ( state.moved_from );

	for ( const stock::text& known : state.known.members ( ) )
		if ( linux_inside ( known, state.moved_from ) )
			gone.push ( known );

	for ( const stock::text& old : gone )
		state.known.remove ( old );

	for ( int32_t i = 0; i < state.folders.count ( ); i++ )
		if ( state.folders.values [ i ] == state.moved_from || linux_inside ( state.folders.values [ i ], state.moved_from ) )
			linux_call ( LINUX_CALL_INOTIFY_RM_WATCH, state.notify, state.folders.keys [ i ] );

	state.moved_waiting = false;
	state.moved_from = stock::text ( );

}

bool os::linux_inside ( const stock::text& path, const stock::text& folder ) {

	return path.size ( ) > folder.size ( ) && path.starts ( folder.get ( ) ) && path [ folder.size ( ) ] == '/';

}

#endif