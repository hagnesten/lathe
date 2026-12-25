#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define FILES_PART_MOST 0x40000000
#define FILES_LOAD_MOST 0x7FFFFFF0ll
#define FILES_REPLACE_TRIES 16
#define FILES_HELD_TRIES 40
#define FILES_HELD_PAUSE 5000000
#define FILES_TICK_MOST 1000000000ll

namespace os {

	enum class file_error : int32_t {

		NONE,
		NOT_FOUND,
		DENIED,
		EXISTS,
		BUSY,
		FULL,
		NOT_FILE,
		NOT_FOLDER,
		NOT_EMPTY,
		BAD_PATH,
		BAD_REQUEST,
		TOO_LARGE,
		CLOSED,
		CANCELED,
		NO_MEMORY,
		FAILED,
		COUNT

	};

	enum class file_mode : int32_t {

		READ,
		WRITE,
		UPDATE,
		CREATE

	};

	enum class file_share : int32_t {

		USUAL,
		ALL,
		READERS,
		NONE

	};

	struct file_facts {

		int64_t size = 0;
		int64_t modified = 0;
		bool folder = false;
		bool link = false;

	};

	struct file {

		void* handle = nullptr;
		int64_t at = 0;

		file ( ) = default;

		file ( const file& ) = delete;

		file ( file&& other );

		~file ( );

		file& operator = ( const file& ) = delete;

		file& operator = ( file&& other );

		file_error open ( const stock::text& path, file_mode mode, file_share share = file_share::USUAL );

		void close ( );

		bool is_open ( ) const;

		file_error read ( void* into, int64_t size, int64_t& got );

		file_error write ( const void* from, int64_t size );

		file_error read_at ( int64_t offset, void* into, int64_t size, int64_t& got ) const;

		file_error write_at ( int64_t offset, const void* from, int64_t size, int64_t* put = nullptr );

		file_error size ( int64_t& out ) const;

		file_error changed ( int64_t& out ) const;

		file_error seek ( int64_t to );

		int64_t position ( ) const;

		file_error truncate ( int64_t size );

		file_error flush ( );

	};

	extern stock::atomic < uint32_t > file_serial;

	const char* file_error_name ( file_error error );

	file_error file_load ( const stock::text& path, stock::list < uint8_t >& out );

	file_error file_save ( const stock::text& path, const void* data, int64_t size );

	file_error file_save ( const stock::text& path, const stock::list < uint8_t >& data );

	file_error file_save_private ( const stock::text& path, const void* data, int64_t size );

	file_error file_replace ( const stock::text& path, const void* data, int64_t size, bool flushed = true );

	file_error file_replace ( const stock::text& path, const stock::list < uint8_t >& data );

	file_error file_look ( const stock::text& path, file_facts& out );

	bool file_exists ( const stock::text& path );

	bool file_is_folder ( const stock::text& path );

	file_error file_size ( const stock::text& path, int64_t& out );

	file_error file_modified ( const stock::text& path, int64_t& out );

	file_error file_remove ( const stock::text& path );

	file_error file_rename ( const stock::text& from, const stock::text& to, bool replace = false );

	file_error file_copy ( const stock::text& from, const stock::text& to, bool replace = false );

	file_error file_forget ( const stock::text& path );

	file_error file_make_runnable ( const stock::text& path );

	int64_t handles_open ( );

}