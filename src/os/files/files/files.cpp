#include "os/files/files/files.h"
#include "os/windows/kernel/kernel.h"
#include "os/windows/files/files.h"
#include "os/linux/files/files.h"
#include "os/process/control/control.h"
#include "os/time/clock/clock.h"
#include "stock/strings/utf/utf.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

constinit stock::atomic < uint32_t > os::file_serial;

os::file::file ( file&& other ) : handle ( other.handle ), at ( other.at ) {

	other.handle = nullptr;
	other.at = 0;

}

os::file::~file ( ) {

	close ( );

}

os::file& os::file::operator = ( file&& other ) {

	if ( this != &other ) {

		close ( );
		handle = other.handle;
		at = other.at;
		other.handle = nullptr;
		other.at = 0;

	}

	return *this;

}

bool os::file::is_open ( ) const {

	return handle != nullptr;

}

os::file_error os::file::read ( void* into, int64_t size, int64_t& got ) {

	file_error bad = read_at ( at, into, size, got );

	at += got;

	return bad;

}

os::file_error os::file::write ( const void* from, int64_t size ) {

	int64_t put = 0;
	file_error bad = write_at ( at, from, size, &put );

	at += put;

	return bad;

}

os::file_error os::file::seek ( int64_t to ) {

	if ( !handle )
		return file_error::CLOSED;

	if ( to < 0 )
		return file_error::BAD_REQUEST;

	at = to;

	return file_error::NONE;

}

int64_t os::file::position ( ) const {

	return at;

}

const char* os::file_error_name ( file_error error ) {

	const char* names [ static_cast < int32_t > ( file_error::COUNT ) ] = { "none", "not found", "denied", "exists", "busy", "full", "not a file", "not a folder", "not empty", "bad path", "bad request", "too large", "closed", "canceled", "no memory", "failed" };
	int32_t which = static_cast < int32_t > ( error );

	return which >= 0 && which < static_cast < int32_t > ( file_error::COUNT ) ? names [ which ] : "unknown";

}

os::file_error os::file_load ( const stock::text& path, stock::list < uint8_t >& out ) {

	file from;
	int64_t size = 0;
	int64_t got = 0;

	out.clear ( );

	file_error bad = from.open ( path, file_mode::READ );

	if ( bad == file_error::NONE )
		bad = from.size ( size );

	if ( bad != file_error::NONE )
		return bad;

	if ( size > FILES_LOAD_MOST )
		return file_error::TOO_LARGE;

	out.resize ( static_cast < int32_t > ( size ) );
	bad = from.read ( out.data ( ), size, got );
	out.cut ( bad == file_error::NONE ? static_cast < int32_t > ( got ) : 0 );

	return bad;

}

os::file_error os::file_save ( const stock::text& path, const void* data, int64_t size ) {

	file to;
	file_error bad = to.open ( path, file_mode::WRITE );

	if ( bad == file_error::NONE )
		bad = to.write ( data, size );

	return bad;

}

os::file_error os::file_save ( const stock::text& path, const stock::list < uint8_t >& data ) {

	return file_save ( path, data.data ( ), data.count ( ) );

}

os::file_error os::file_replace ( const stock::text& path, const stock::list < uint8_t >& data ) {

	return file_replace ( path, data.data ( ), data.count ( ) );

}

bool os::file_exists ( const stock::text& path ) {

	file_facts facts;

	return file_look ( path, facts ) == file_error::NONE;

}

bool os::file_is_folder ( const stock::text& path ) {

	file_facts facts;

	return file_look ( path, facts ) == file_error::NONE && facts.folder;

}

os::file_error os::file_size ( const stock::text& path, int64_t& out ) {

	file_facts facts;
	file_error bad = file_look ( path, facts );

	out = facts.size;

	return bad == file_error::NONE && facts.folder ? file_error::NOT_FILE : bad;

}

os::file_error os::file_modified ( const stock::text& path, int64_t& out ) {

	file_facts facts;
	file_error bad = file_look ( path, facts );

	out = facts.modified;

	return bad;

}

#if defined ( _WIN32 )

os::file_error os::file::open ( const stock::text& path, file_mode mode, file_share share ) {

	stock::list < wchar_t > wide;

	close ( );

	file_error bad = win32_path ( path, wide );

	if ( bad != file_error::NONE )
		return bad;

	uint32_t access = mode == file_mode::READ ? WIN32_GENERIC_READ : WIN32_GENERIC_READ | WIN32_GENERIC_WRITE;
	uint32_t creation = mode == file_mode::READ ? WIN32_OPEN_EXISTING : mode == file_mode::WRITE ? WIN32_CREATE_ALWAYS : mode == file_mode::UPDATE ? WIN32_OPEN_ALWAYS : WIN32_CREATE_NEW;
	uint32_t sharing = WIN32_SHARE_READ;

	if ( share == file_share::ALL || ( share == file_share::USUAL && mode == file_mode::READ ) )
		sharing = WIN32_SHARE_READ | WIN32_SHARE_WRITE | WIN32_SHARE_DELETE;

	if ( share == file_share::NONE )
		sharing = 0;

	void* made = CreateFileW ( wide.data ( ), access, sharing, nullptr, creation, WIN32_ATTRIBUTE_NORMAL, nullptr );

	if ( made == WIN32_HANDLE_NONE )
		return win32_failure ( wide.data ( ), GetLastError ( ) );

	handle = made;
	at = 0;

	return file_error::NONE;

}

void os::file::close ( ) {

	if ( handle )
		CloseHandle ( handle );

	handle = nullptr;
	at = 0;

}

os::file_error os::file::read_at ( int64_t offset, void* into, int64_t size, int64_t& got ) const {

	uint8_t* out = static_cast < uint8_t* > ( into );

	got = 0;

	if ( !handle )
		return file_error::CLOSED;

	if ( offset < 0 || size < 0 || ( size > 0 && !into ) )
		return file_error::BAD_REQUEST;

	while ( got < size ) {

		win32_overlapped where = { };
		int64_t from = offset + got;
		uint32_t part = static_cast < uint32_t > ( stock::min < int64_t > ( size - got, FILES_PART_MOST ) );
		uint32_t done = 0;

		where.offset = static_cast < uint32_t > ( from );
		where.offset_high = static_cast < uint32_t > ( from >> 32 );

		if ( !ReadFile ( handle, out + got, part, &done, &where ) ) {

			uint32_t code = GetLastError ( );

			return code == WIN32_ERROR_HANDLE_EOF ? file_error::NONE : win32_error ( code );

		}

		if ( done == 0 )
			break;

		got += done;

	}

	return file_error::NONE;

}

os::file_error os::file::write_at ( int64_t offset, const void* from, int64_t size, int64_t* put ) {

	const uint8_t* in = static_cast < const uint8_t* > ( from );
	int64_t sent = 0;
	file_error bad = file_error::NONE;

	if ( put )
		*put = 0;

	if ( !handle )
		return file_error::CLOSED;

	if ( offset < 0 || size < 0 || ( size > 0 && !from ) )
		return file_error::BAD_REQUEST;

	while ( sent < size && bad == file_error::NONE ) {

		win32_overlapped where = { };
		int64_t to = offset + sent;
		uint32_t part = static_cast < uint32_t > ( stock::min < int64_t > ( size - sent, FILES_PART_MOST ) );
		uint32_t done = 0;

		where.offset = static_cast < uint32_t > ( to );
		where.offset_high = static_cast < uint32_t > ( to >> 32 );

		if ( !WriteFile ( handle, in + sent, part, &done, &where ) )
			bad = win32_error ( GetLastError ( ) );
		else if ( done == 0 )
			bad = file_error::FULL;

		sent += done;

	}

	if ( put )
		*put = sent;

	return bad;

}

os::file_error os::file::size ( int64_t& out ) const {

	out = 0;

	if ( !handle )
		return file_error::CLOSED;

	if ( !GetFileSizeEx ( handle, &out ) )
		return win32_error ( GetLastError ( ) );

	return file_error::NONE;

}

os::file_error os::file::changed ( int64_t& out ) const {

	win32_file_basics found = { };

	out = 0;

	if ( !handle )
		return file_error::CLOSED;

	if ( !GetFileInformationByHandleEx ( handle, WIN32_FILE_INFO_BASIC, &found, sizeof ( found ) ) )
		return win32_error ( GetLastError ( ) );

	out = ( found.changed - WIN32_TIME_UNIX_START ) * 100;

	return file_error::NONE;

}

os::file_error os::file::truncate ( int64_t size ) {

	win32_end_of_file end = { size };

	if ( !handle )
		return file_error::CLOSED;

	if ( size < 0 )
		return file_error::BAD_REQUEST;

	if ( !SetFileInformationByHandle ( handle, WIN32_FILE_INFO_END_OF_FILE, &end, sizeof ( end ) ) )
		return win32_error ( GetLastError ( ) );

	return file_error::NONE;

}

os::file_error os::file::flush ( ) {

	if ( !handle )
		return file_error::CLOSED;

	if ( !FlushFileBuffers ( handle ) )
		return win32_error ( GetLastError ( ) );

	return file_error::NONE;

}

void os::win32_move_on ( void* made, const wchar_t* onto ) {

	win32_file_facts old;
	win32_file_time stamp;

	if ( !GetFileAttributesExW ( onto, 0, &old ) || !GetFileTime ( made, nullptr, nullptr, &stamp ) )
		return;

	int64_t behind = win32_time ( old.written ) - win32_time ( stamp );

	if ( behind < 0 || behind > FILES_TICK_MOST )
		return;

	uint64_t next = ( static_cast < uint64_t > ( old.written.high ) << 32 | old.written.low ) + 1;

	stamp.low = static_cast < uint32_t > ( next );
	stamp.high = static_cast < uint32_t > ( next >> 32 );
	SetFileTime ( made, nullptr, nullptr, &stamp );

}

os::file_error os::win32_move_over ( const wchar_t* from, const wchar_t* onto, uint32_t how ) {

	uint32_t code = 0;

	for ( int32_t tries = 0; tries < FILES_HELD_TRIES; tries++ ) {

		if ( MoveFileExW ( from, onto, how ) )
			return file_error::NONE;

		code = GetLastError ( );

		uint32_t kind = GetFileAttributesW ( onto );
		bool held = code == WIN32_ERROR_SHARING_VIOLATION || code == WIN32_ERROR_ACCESS_DENIED;

		if ( !held || kind == WIN32_ATTRIBUTES_INVALID || ( kind & ( WIN32_ATTRIBUTE_DIRECTORY | WIN32_ATTRIBUTE_READONLY ) ) )
			break;

		clock_rest ( FILES_HELD_PAUSE );

	}

	return win32_failure ( onto, code );

}

os::file_error os::file_replace ( const stock::text& path, const void* data, int64_t size, bool flushed ) {

	stock::list < wchar_t > wide;
	file_error bad = win32_path ( path, wide );

	if ( bad != file_error::NONE )
		return bad;

	int32_t folder = wide.count ( );

	while ( folder > 0 && wide [ folder - 1 ] != L'\\' )
		folder--;

	for ( int32_t tries = 0; tries < FILES_REPLACE_TRIES; tries++ ) {

		stock::list < wchar_t > beside;
		stock::list < wchar_t > name;
		stock::writer label;
		file temp;

		label.add ( "~lathe-" ).hex ( process_id ( ), 0 ).letter ( '-' ).hex ( file_serial.add ( 1 ), 0 ).add ( ".tmp" );
		stock::widen ( label.get ( ), label.size ( ), name );
		beside.add ( wide.data ( ), folder );
		beside.add ( name.data ( ), name.count ( ) );
		beside.push ( 0 );

		void* made = CreateFileW ( beside.data ( ), WIN32_GENERIC_READ | WIN32_GENERIC_WRITE, 0, nullptr, WIN32_CREATE_NEW, WIN32_ATTRIBUTE_NORMAL, nullptr );

		if ( made == WIN32_HANDLE_NONE ) {

			uint32_t code = GetLastError ( );

			if ( code == WIN32_ERROR_FILE_EXISTS || code == WIN32_ERROR_ALREADY_EXISTS )
				continue;

			return win32_failure ( beside.data ( ), code );

		}

		temp.handle = made;
		bad = temp.write ( data, size );

		if ( bad == file_error::NONE )
			win32_move_on ( made, wide.data ( ) );

		if ( bad == file_error::NONE && flushed )
			bad = temp.flush ( );

		temp.close ( );

		if ( bad == file_error::NONE )
			bad = win32_move_over ( beside.data ( ), wide.data ( ), flushed ? WIN32_MOVE_REPLACE | WIN32_MOVE_WRITE_THROUGH : WIN32_MOVE_REPLACE );

		if ( bad != file_error::NONE )
			DeleteFileW ( beside.data ( ) );

		return bad;

	}

	return file_error::EXISTS;

}

os::file_error os::file_save_private ( const stock::text& path, const void* data, int64_t size ) {

	return file_save ( path, data, size );

}

os::file_error os::file_make_runnable ( const stock::text& path ) {

	return file_exists ( path ) ? file_error::NONE : file_error::NOT_FOUND;

}

os::file_error os::file_look ( const stock::text& path, file_facts& out ) {

	stock::list < wchar_t > wide;
	win32_file_facts found = { };

	out = file_facts ( );

	file_error bad = win32_path ( path, wide );

	if ( bad != file_error::NONE )
		return bad;

	if ( !GetFileAttributesExW ( wide.data ( ), 0, &found ) ) {

		win32_find_data seen;
		uint32_t code = GetLastError ( );

		if ( code != WIN32_ERROR_SHARING_VIOLATION )
			return win32_error ( code );

		void* search = FindFirstFileW ( wide.data ( ), &seen );

		if ( search == WIN32_HANDLE_NONE )
			return win32_error ( GetLastError ( ) );

		FindClose ( search );
		found.attributes = seen.attributes;
		found.written = seen.written;
		found.size_high = seen.size_high;
		found.size_low = seen.size_low;

	}

	out.folder = ( found.attributes & WIN32_ATTRIBUTE_DIRECTORY ) != 0;
	out.link = ( found.attributes & WIN32_ATTRIBUTE_REPARSE ) != 0;
	out.size = out.folder ? 0 : static_cast < int64_t > ( ( static_cast < uint64_t > ( found.size_high ) << 32 ) | found.size_low );
	out.modified = win32_time ( found.written );

	return file_error::NONE;

}

os::file_error os::file_remove ( const stock::text& path ) {

	stock::list < wchar_t > wide;
	file_error bad = win32_path ( path, wide );

	if ( bad != file_error::NONE )
		return bad;

	if ( !DeleteFileW ( wide.data ( ) ) )
		return win32_failure ( wide.data ( ), GetLastError ( ) );

	return file_error::NONE;

}

os::file_error os::file_rename ( const stock::text& from, const stock::text& to, bool replace ) {

	stock::list < wchar_t > wide_from;
	stock::list < wchar_t > wide_to;
	file_error bad = win32_path ( from, wide_from );

	if ( bad == file_error::NONE )
		bad = win32_path ( to, wide_to );

	if ( bad != file_error::NONE )
		return bad;

	if ( !MoveFileExW ( wide_from.data ( ), wide_to.data ( ), WIN32_MOVE_COPY_ALLOWED | ( replace ? WIN32_MOVE_REPLACE : 0u ) ) )
		return win32_failure ( wide_to.data ( ), GetLastError ( ) );

	return file_error::NONE;

}

os::file_error os::file_copy ( const stock::text& from, const stock::text& to, bool replace ) {

	stock::list < wchar_t > wide_from;
	stock::list < wchar_t > wide_to;
	file_error bad = win32_path ( from, wide_from );

	if ( bad == file_error::NONE )
		bad = win32_path ( to, wide_to );

	if ( bad != file_error::NONE )
		return bad;

	if ( !CopyFileW ( wide_from.data ( ), wide_to.data ( ), replace ? 0 : 1 ) ) {

		uint32_t code = GetLastError ( );

		bad = win32_failure ( wide_from.data ( ), code );

		return bad == file_error::DENIED ? win32_failure ( wide_to.data ( ), code ) : bad;

	}

	return file_error::NONE;

}

os::file_error os::file_forget ( const stock::text& path ) {

	stock::list < wchar_t > wide;
	file_error bad = win32_path ( path, wide );

	if ( bad != file_error::NONE )
		return bad;

	void* made = CreateFileW ( wide.data ( ), WIN32_GENERIC_READ, WIN32_SHARE_READ | WIN32_SHARE_WRITE | WIN32_SHARE_DELETE, nullptr, WIN32_OPEN_EXISTING, WIN32_FLAG_NO_BUFFERING, nullptr );

	if ( made == WIN32_HANDLE_NONE )
		return win32_failure ( wide.data ( ), GetLastError ( ) );

	CloseHandle ( made );

	return file_error::NONE;

}

int64_t os::handles_open ( ) {

	uint32_t count = 0;

	GetProcessHandleCount ( GetCurrentProcess ( ), &count );

	return count;

}

#elif defined ( __linux__ )

os::file_error os::file::open ( const stock::text& path, file_mode mode, file_share share ) {

	close ( );

	file_error bad = linux_path ( path );

	if ( bad != file_error::NONE )
		return bad;

	int32_t flags = LINUX_O_CLOEXEC | LINUX_O_NOCTTY | ( mode == file_mode::READ ? LINUX_O_RDONLY : LINUX_O_RDWR );

	if ( mode == file_mode::WRITE || mode == file_mode::UPDATE )
		flags |= LINUX_O_CREAT;

	if ( mode == file_mode::CREATE )
		flags |= LINUX_O_CREAT | LINUX_O_EXCL;

	int64_t opened = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path.get ( ), flags, LINUX_FILE_MODE );

	if ( linux_failed ( opened ) )
		return linux_file_error ( opened );

	int32_t made = static_cast < int32_t > ( opened );
	linux_file_facts facts = { };

	if ( linux_failed ( linux_call ( LINUX_CALL_FSTAT, made, &facts ) ) || ( facts.mode & LINUX_S_IFMT ) == LINUX_S_IFDIR ) {

		linux_call ( LINUX_CALL_CLOSE, made );

		return file_error::NOT_FILE;

	}

	bad = linux_share_take ( made, mode == file_mode::READ ? LINUX_SHARE_READ : LINUX_SHARE_READ | LINUX_SHARE_WRITE, linux_share_of ( mode, share ) );

	if ( bad == file_error::NONE && mode == file_mode::WRITE && facts.size > 0 && linux_failed ( linux_call ( LINUX_CALL_FTRUNCATE, made, 0 ) ) )
		bad = file_error::DENIED;

	if ( bad != file_error::NONE ) {

		linux_call ( LINUX_CALL_CLOSE, made );

		return bad;

	}

	handle = linux_handle ( made );
	at = 0;

	return file_error::NONE;

}

void os::file::close ( ) {

	if ( handle )
		linux_call ( LINUX_CALL_CLOSE, linux_file_of ( handle ) );

	handle = nullptr;
	at = 0;

}

os::file_error os::file::read_at ( int64_t offset, void* into, int64_t size, int64_t& got ) const {

	uint8_t* out = static_cast < uint8_t* > ( into );

	got = 0;

	if ( !handle )
		return file_error::CLOSED;

	if ( offset < 0 || size < 0 || ( size > 0 && !into ) )
		return file_error::BAD_REQUEST;

	while ( got < size ) {

		int64_t done = linux_call ( LINUX_CALL_PREAD, linux_file_of ( handle ), out + got, stock::min < int64_t > ( size - got, FILES_PART_MOST ), offset + got );

		if ( done == -LINUX_EINTR )
			continue;

		if ( linux_failed ( done ) )
			return linux_file_error ( done );

		if ( done == 0 )
			break;

		got += done;

	}

	return file_error::NONE;

}

os::file_error os::file::write_at ( int64_t offset, const void* from, int64_t size, int64_t* put ) {

	const uint8_t* in = static_cast < const uint8_t* > ( from );
	int64_t sent = 0;
	file_error bad = file_error::NONE;

	if ( put )
		*put = 0;

	if ( !handle )
		return file_error::CLOSED;

	if ( offset < 0 || size < 0 || ( size > 0 && !from ) )
		return file_error::BAD_REQUEST;

	while ( sent < size && bad == file_error::NONE ) {

		int64_t done = linux_call ( LINUX_CALL_PWRITE, linux_file_of ( handle ), in + sent, stock::min < int64_t > ( size - sent, FILES_PART_MOST ), offset + sent );

		if ( done == -LINUX_EINTR )
			continue;

		if ( linux_failed ( done ) )
			bad = linux_file_error ( done );
		else if ( done == 0 )
			bad = file_error::FULL;
		else
			sent += done;

	}

	if ( put )
		*put = sent;

	return bad;

}

os::file_error os::file::size ( int64_t& out ) const {

	linux_file_facts facts = { };

	out = 0;

	if ( !handle )
		return file_error::CLOSED;

	int64_t result = linux_call ( LINUX_CALL_FSTAT, linux_file_of ( handle ), &facts );

	if ( linux_failed ( result ) )
		return linux_file_error ( result );

	out = facts.size;

	return file_error::NONE;

}

os::file_error os::file::changed ( int64_t& out ) const {

	linux_file_facts facts = { };

	out = 0;

	if ( !handle )
		return file_error::CLOSED;

	int64_t result = linux_call ( LINUX_CALL_FSTAT, linux_file_of ( handle ), &facts );

	if ( linux_failed ( result ) )
		return linux_file_error ( result );

	out = linux_stamp ( facts.changed );

	return file_error::NONE;

}

os::file_error os::file::truncate ( int64_t size ) {

	if ( !handle )
		return file_error::CLOSED;

	if ( size < 0 )
		return file_error::BAD_REQUEST;

	return linux_file_error ( linux_call ( LINUX_CALL_FTRUNCATE, linux_file_of ( handle ), size ) );

}

os::file_error os::file::flush ( ) {

	if ( !handle )
		return file_error::CLOSED;

	return linux_file_error ( linux_call ( LINUX_CALL_FSYNC, linux_file_of ( handle ) ) );

}

os::file_error os::file_replace ( const stock::text& path, const void* data, int64_t size, bool flushed ) {

	file_error bad = linux_path ( path );

	if ( bad != file_error::NONE )
		return bad;

	if ( linux_share_busy ( path.get ( ), LINUX_SHARE_DELETE ) )
		return file_error::BUSY;

	int32_t folder = path.size ( );
	linux_file_facts old = { };
	bool kept = !linux_failed ( linux_call ( LINUX_CALL_NEWFSTATAT, LINUX_AT_HERE, path.get ( ), &old, 0 ) );

	if ( kept && ( old.mode & LINUX_S_IFMT ) == LINUX_S_IFDIR )
		return file_error::NOT_FILE;

	while ( folder > 0 && path [ folder - 1 ] != '/' )
		folder--;

	for ( int32_t tries = 0; tries < FILES_REPLACE_TRIES; tries++ ) {

		stock::writer beside;

		beside.add ( path.get ( ), folder ).add ( "~lathe-" ).hex ( process_id ( ), 0 ).letter ( '-' ).hex ( file_serial.add ( 1 ), 0 ).add ( ".tmp" );

		int64_t made = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, beside.get ( ), LINUX_O_RDWR | LINUX_O_CREAT | LINUX_O_EXCL | LINUX_O_CLOEXEC, LINUX_FILE_MODE );

		if ( made == -LINUX_EEXIST )
			continue;

		if ( linux_failed ( made ) )
			return linux_file_error ( made );

		file temp;

		temp.handle = linux_handle ( static_cast < int32_t > ( made ) );
		bad = temp.write ( data, size );

		if ( bad == file_error::NONE && kept )
			linux_call ( LINUX_CALL_FCHMOD, made, old.mode & 07777u );

		if ( bad == file_error::NONE && kept )
			linux_move_on ( made, old );

		if ( bad == file_error::NONE && flushed )
			bad = temp.flush ( );

		temp.close ( );

		if ( bad == file_error::NONE )
			bad = linux_file_error ( linux_call ( LINUX_CALL_RENAMEAT2, LINUX_AT_HERE, beside.get ( ), LINUX_AT_HERE, path.get ( ), 0 ) );

		if ( bad != file_error::NONE )
			linux_call ( LINUX_CALL_UNLINKAT, LINUX_AT_HERE, beside.get ( ), 0 );

		return bad;

	}

	return file_error::EXISTS;

}

os::file_error os::file_save_private ( const stock::text& path, const void* data, int64_t size ) {

	file_error bad = linux_path ( path );

	if ( bad != file_error::NONE )
		return bad;

	linux_call ( LINUX_CALL_UNLINKAT, LINUX_AT_HERE, path.get ( ), 0 );

	int64_t made = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path.get ( ), LINUX_O_RDWR | LINUX_O_CREAT | LINUX_O_EXCL | LINUX_O_CLOEXEC, LINUX_PRIVATE_MODE );

	if ( linux_failed ( made ) )
		return linux_file_error ( made );

	file into;

	into.handle = linux_handle ( static_cast < int32_t > ( made ) );

	return into.write ( data, size );

}

os::file_error os::file_make_runnable ( const stock::text& path ) {

	file_error bad = linux_path ( path );
	linux_file_facts facts = { };

	if ( bad != file_error::NONE )
		return bad;

	int64_t result = linux_call ( LINUX_CALL_NEWFSTATAT, LINUX_AT_HERE, path.get ( ), &facts, 0 );

	if ( linux_failed ( result ) )
		return linux_file_error ( result );

	return linux_file_error ( linux_call ( LINUX_CALL_FCHMODAT, LINUX_AT_HERE, path.get ( ), ( facts.mode & 07777u ) | ( facts.mode & 0444u ) >> 2 ) );

}
os::file_error os::file_look ( const stock::text& path, file_facts& out ) {

	out = file_facts ( );

	file_error bad = linux_path ( path );

	if ( bad != file_error::NONE )
		return bad;

	return linux_look ( LINUX_AT_HERE, path.get ( ), out );

}

os::file_error os::file_remove ( const stock::text& path ) {

	file_error bad = linux_path ( path );

	if ( bad != file_error::NONE )
		return bad;

	if ( linux_share_busy ( path.get ( ), LINUX_SHARE_DELETE ) )
		return file_error::BUSY;

	return linux_file_error ( linux_call ( LINUX_CALL_UNLINKAT, LINUX_AT_HERE, path.get ( ), 0 ) );

}

os::file_error os::file_rename ( const stock::text& from, const stock::text& to, bool replace ) {

	file_error bad = linux_path ( from );

	if ( bad == file_error::NONE )
		bad = linux_path ( to );

	if ( bad != file_error::NONE )
		return bad;

	if ( linux_share_busy ( from.get ( ), LINUX_SHARE_DELETE ) || ( replace && linux_share_busy ( to.get ( ), LINUX_SHARE_DELETE ) ) )
		return file_error::BUSY;

	int64_t result = linux_call ( LINUX_CALL_RENAMEAT2, LINUX_AT_HERE, from.get ( ), LINUX_AT_HERE, to.get ( ), replace ? 0 : LINUX_RENAME_NOREPLACE );

	if ( result == -LINUX_EINVAL && !replace ) {

		linux_file_facts facts = { };

		if ( !linux_failed ( linux_call ( LINUX_CALL_NEWFSTATAT, LINUX_AT_HERE, to.get ( ), &facts, LINUX_AT_SYMLINK_NOFOLLOW ) ) )
			return file_error::EXISTS;

		result = linux_call ( LINUX_CALL_RENAMEAT2, LINUX_AT_HERE, from.get ( ), LINUX_AT_HERE, to.get ( ), 0 );

	}

	if ( result == -LINUX_EXDEV ) {

		file_facts facts;

		if ( linux_look ( LINUX_AT_HERE, from.get ( ), facts ) == file_error::NONE && !facts.folder ) {

			bad = file_copy ( from, to, replace );

			return bad == file_error::NONE ? file_remove ( from ) : bad;

		}

	}

	return linux_file_error ( result );

}

os::file_error os::file_copy ( const stock::text& from, const stock::text& to, bool replace ) {

	file_error bad = linux_path ( from );

	if ( bad == file_error::NONE )
		bad = linux_path ( to );

	if ( bad != file_error::NONE )
		return bad;

	file source;

	bad = source.open ( from, file_mode::READ );

	if ( bad != file_error::NONE )
		return bad;

	int32_t in = linux_file_of ( source.handle );
	linux_file_facts facts = { };

	if ( linux_failed ( linux_call ( LINUX_CALL_FSTAT, in, &facts ) ) )
		return file_error::FAILED;

	if ( linux_share_busy ( to.get ( ), LINUX_SHARE_WRITE ) )
		return file_error::BUSY;

	int32_t flags = LINUX_O_WRONLY | LINUX_O_CREAT | LINUX_O_TRUNC | LINUX_O_CLOEXEC | ( replace ? 0 : LINUX_O_EXCL );
	int64_t made = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, to.get ( ), flags, facts.mode & 07777u );

	if ( linux_failed ( made ) )
		return linux_file_error ( made );

	int32_t out = static_cast < int32_t > ( made );
	int64_t done = 0;

	while ( done < facts.size && bad == file_error::NONE ) {

		int64_t moved = linux_call ( LINUX_CALL_COPY_FILE_RANGE, in, nullptr, out, nullptr, stock::min < int64_t > ( facts.size - done, 0x40000000 ), 0 );

		if ( moved == -LINUX_EINTR )
			continue;

		if ( linux_failed ( moved ) || moved == 0 )
			break;

		done += moved;

	}

	if ( done < facts.size ) {

		uint8_t* piece = static_cast < uint8_t* > ( stock::allocate ( LINUX_COPY_PIECE, stock::memory_tag::FILES ) );

		while ( bad == file_error::NONE ) {

			int64_t got = linux_call ( LINUX_CALL_PREAD, in, piece, LINUX_COPY_PIECE, done );

			if ( got == -LINUX_EINTR )
				continue;

			if ( linux_failed ( got ) ) {

				bad = linux_file_error ( got );

				break;

			}

			if ( got == 0 )
				break;

			int64_t put = 0;

			while ( put < got && bad == file_error::NONE ) {

				int64_t wrote = linux_call ( LINUX_CALL_PWRITE, out, piece + put, got - put, done + put );

				if ( wrote == -LINUX_EINTR )
					continue;

				if ( linux_failed ( wrote ) )
					bad = linux_file_error ( wrote );
				else
					put += wrote;

			}

			done += got;

		}

		stock::release ( piece );

	}

	if ( bad == file_error::NONE ) {

		linux_time times [ 2 ] = { facts.accessed, facts.modified };

		linux_call ( LINUX_CALL_FCHMOD, out, facts.mode & 07777u );
		linux_call ( LINUX_CALL_UTIMENSAT, out, nullptr, times, 0 );

	}

	linux_call ( LINUX_CALL_CLOSE, out );

	return bad;

}

os::file_error os::file_forget ( const stock::text& path ) {

	file_error bad = linux_path ( path );

	if ( bad != file_error::NONE )
		return bad;

	int64_t opened = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path.get ( ), LINUX_O_RDONLY | LINUX_O_CLOEXEC, 0 );

	if ( linux_failed ( opened ) )
		return linux_file_error ( opened );

	linux_call ( LINUX_CALL_FADVISE, opened, 0, 0, LINUX_FADVISE_DONTNEED );
	linux_call ( LINUX_CALL_CLOSE, opened );

	return file_error::NONE;

}

int64_t os::handles_open ( ) {

	file_error bad = file_error::NONE;
	int32_t folder = linux_folder_open ( "/proc/self/fd", bad );
	stock::list < stock::text > names;

	if ( folder < 0 )
		return 0;

	linux_folder_scan ( folder, names );
	linux_call ( LINUX_CALL_CLOSE, folder );

	return names.count ( ) - 1;

}

#endif