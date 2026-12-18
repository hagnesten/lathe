#include "os/files/mapping/mapping.h"
#include "os/windows/kernel/kernel.h"
#include "os/windows/files/files.h"
#include "os/linux/files/files.h"

bool os::file_map::is_open ( ) const {

	return file != nullptr;

}

os::file_map::file_map ( file_map&& other ) : file ( other.file ), mapping ( other.mapping ), data ( other.data ), size ( other.size ), writable ( other.writable ) {

	other.file = nullptr;
	other.mapping = nullptr;
	other.data = nullptr;
	other.size = 0;
	other.writable = false;

}

os::file_map::~file_map ( ) {

	close ( );

}

os::file_map& os::file_map::operator = ( file_map&& other ) {

	if ( this != &other ) {

		close ( );
		file = other.file;
		mapping = other.mapping;
		data = other.data;
		size = other.size;
		writable = other.writable;
		other.file = nullptr;
		other.mapping = nullptr;
		other.data = nullptr;
		other.size = 0;
		other.writable = false;

	}

	return *this;

}

#if defined ( _WIN32 )

os::file_error os::file_map::open ( const stock::text& path, map_mode mode, int64_t least ) {

	stock::list < wchar_t > wide;

	close ( );

	if ( least < 0 || ( mode == map_mode::READ && least > 0 ) )
		return file_error::BAD_REQUEST;

	file_error bad = win32_path ( path, wide );

	if ( bad != file_error::NONE )
		return bad;

	bool write = mode == map_mode::WRITE;
	uint32_t access = write ? WIN32_GENERIC_READ | WIN32_GENERIC_WRITE : WIN32_GENERIC_READ;
	uint32_t creation = write && least > 0 ? WIN32_OPEN_ALWAYS : WIN32_OPEN_EXISTING;
	void* opened = CreateFileW ( wide.data ( ), access, WIN32_SHARE_READ, nullptr, creation, WIN32_ATTRIBUTE_NORMAL, nullptr );

	if ( opened == WIN32_HANDLE_NONE )
		return win32_failure ( wide.data ( ), GetLastError ( ) );

	int64_t length = 0;

	file = opened;
	writable = write;

	if ( !GetFileSizeEx ( opened, &length ) ) {

		bad = win32_error ( GetLastError ( ) );
		close ( );

		return bad;

	}

	if ( write && least > length )
		length = least;

	if ( length == 0 )
		return file_error::NONE;

	uint64_t whole = static_cast < uint64_t > ( length );

	mapping = CreateFileMappingW ( opened, nullptr, write ? WIN32_PAGE_READWRITE : WIN32_PAGE_READONLY, static_cast < uint32_t > ( whole >> 32 ), static_cast < uint32_t > ( whole ), nullptr );

	if ( !mapping ) {

		bad = win32_error ( GetLastError ( ) );
		close ( );

		return bad;

	}

	data = static_cast < uint8_t* > ( MapViewOfFile ( mapping, write ? WIN32_MAP_WRITE : WIN32_MAP_READ, 0, 0, 0 ) );

	if ( !data ) {

		bad = win32_error ( GetLastError ( ) );
		close ( );

		return bad == file_error::NONE ? file_error::NO_MEMORY : bad;

	}

	size = length;

	return file_error::NONE;

}

os::file_error os::file_map::flush ( ) {

	if ( !file )
		return file_error::CLOSED;

	if ( !writable || !data )
		return file_error::NONE;

	if ( !FlushViewOfFile ( data, 0 ) || !FlushFileBuffers ( file ) )
		return win32_error ( GetLastError ( ) );

	return file_error::NONE;

}

void os::file_map::close ( ) {

	if ( data )
		UnmapViewOfFile ( data );

	if ( mapping )
		CloseHandle ( mapping );

	if ( file )
		CloseHandle ( file );

	file = nullptr;
	mapping = nullptr;
	data = nullptr;
	size = 0;
	writable = false;

}

#elif defined ( __linux__ )

os::file_error os::file_map::open ( const stock::text& path, map_mode mode, int64_t least ) {

	close ( );

	if ( least < 0 || ( mode == map_mode::READ && least > 0 ) )
		return file_error::BAD_REQUEST;

	file_error bad = linux_path ( path );

	if ( bad != file_error::NONE )
		return bad;

	bool write = mode == map_mode::WRITE;
	int32_t flags = LINUX_O_CLOEXEC | LINUX_O_NOCTTY | ( write ? LINUX_O_RDWR : LINUX_O_RDONLY ) | ( write && least > 0 ? LINUX_O_CREAT : 0 );
	int64_t opened = linux_call ( LINUX_CALL_OPENAT, LINUX_AT_HERE, path.get ( ), flags, LINUX_FILE_MODE );

	if ( linux_failed ( opened ) )
		return linux_file_error ( opened );

	int32_t made = static_cast < int32_t > ( opened );
	linux_file_facts facts = { };

	file = linux_handle ( made );
	writable = write;

	if ( linux_failed ( linux_call ( LINUX_CALL_FSTAT, made, &facts ) ) || ( facts.mode & LINUX_S_IFMT ) == LINUX_S_IFDIR ) {

		close ( );

		return file_error::NOT_FILE;

	}

	bad = linux_share_take ( made, write ? LINUX_SHARE_READ | LINUX_SHARE_WRITE : LINUX_SHARE_READ, LINUX_SHARE_READ );

	if ( bad != file_error::NONE ) {

		close ( );

		return bad;

	}

	int64_t length = facts.size;

	if ( write && least > length ) {

		int64_t grown = linux_call ( LINUX_CALL_FTRUNCATE, made, least );

		if ( linux_failed ( grown ) ) {

			bad = linux_file_error ( grown );
			close ( );

			return bad;

		}

		length = least;

	}

	if ( length == 0 )
		return file_error::NONE;

	data = static_cast < uint8_t* > ( linux_map ( nullptr, length, LINUX_PROT_READ | ( write ? LINUX_PROT_WRITE : 0 ), LINUX_MAP_SHARED, made, 0 ) );

	if ( !data ) {

		close ( );

		return file_error::NO_MEMORY;

	}

	size = length;

	return file_error::NONE;

}

os::file_error os::file_map::flush ( ) {

	if ( !file )
		return file_error::CLOSED;

	if ( !writable || !data )
		return file_error::NONE;

	int64_t result = linux_call ( LINUX_CALL_MSYNC, data, size, LINUX_MS_SYNC );

	if ( !linux_failed ( result ) )
		result = linux_call ( LINUX_CALL_FSYNC, linux_file_of ( file ) );

	return linux_file_error ( result );

}

void os::file_map::close ( ) {

	if ( data )
		linux_call ( LINUX_CALL_MUNMAP, data, size );

	if ( file )
		linux_call ( LINUX_CALL_CLOSE, linux_file_of ( file ) );

	file = nullptr;
	mapping = nullptr;
	data = nullptr;
	size = 0;
	writable = false;

}

#endif