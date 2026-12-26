#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "os/linux/kernel/kernel.h"
#include "os/files/files/files.h"
#include "os/files/reading/reading.h"
#include "os/files/watching/watching.h"

#if defined ( __linux__ )

#if !defined ( __aarch64__ )

#define LINUX_CALL_FADVISE 221
#define LINUX_CALL_UTIMENSAT 280

#endif

#define LINUX_FADVISE_DONTNEED 4
#define LINUX_FOLDER_BUFFER 32768
#define LINUX_FILE_MODE 0666
#define LINUX_PRIVATE_MODE 0600
#define LINUX_FOLDER_MODE 0777
#define LINUX_TEMP_MODE 0700
#define LINUX_COPY_PIECE 1048576

#define LINUX_IN_MODIFY 0x00000002u
#define LINUX_IN_ATTRIB 0x00000004u
#define LINUX_IN_CLOSE_WRITE 0x00000008u
#define LINUX_IN_MOVED_FROM 0x00000040u
#define LINUX_IN_MOVED_TO 0x00000080u
#define LINUX_IN_CREATE 0x00000100u
#define LINUX_IN_DELETE 0x00000200u
#define LINUX_IN_DELETE_SELF 0x00000400u
#define LINUX_IN_MOVE_SELF 0x00000800u
#define LINUX_IN_Q_OVERFLOW 0x00004000u
#define LINUX_IN_IGNORED 0x00008000u
#define LINUX_IN_ONLYDIR 0x01000000u
#define LINUX_IN_EXCL_UNLINK 0x04000000u
#define LINUX_IN_ISDIR 0x40000000u
#define LINUX_IN_NONBLOCK 0x800
#define LINUX_IN_CLOEXEC 0x80000

#define LINUX_F_OFD_GETLK 36
#define LINUX_F_OFD_SETLK 37
#define LINUX_RANGE_READ 0
#define LINUX_RANGE_WRITE 1
#define LINUX_RANGE_NONE 2
#define LINUX_SHARE_BASE 0x7FFFFFFF00000000ll
#define LINUX_SHARE_READ 0x1u
#define LINUX_SHARE_WRITE 0x2u
#define LINUX_SHARE_DELETE 0x4u
#define LINUX_SHARE_ALL 0x7u
#define LINUX_SHARE_KINDS 3

namespace os {

	struct linux_range_lock {

		int16_t kind = LINUX_RANGE_NONE;
		int16_t whence = 0;
		int32_t padding = 0;
		int64_t start = 0;
		int64_t length = 0;
		int32_t process = 0;
		int32_t padding_more = 0;

	};

	struct linux_notify {

		int32_t watch;
		uint32_t mask;
		uint32_t cookie;
		uint32_t length;

	};

	struct watch_state {

		int32_t notify = -1;
		uint8_t* buffer = nullptr;
		stock::table < int32_t, stock::text > folders;
		stock::group < stock::text > known;
		stock::text moved_from;
		uint32_t moved_cookie = 0;
		bool moved_folder = false;
		bool moved_waiting = false;

	};

	struct reading_slot {

		int32_t job = -1;
		uint32_t asked = 0;

	};

	struct reading_state {

		stock::list < void* > files;
		stock::list < bool > uncached;
		stock::list < reading_slot > slots;
		stock::list < read_job > jobs;
		stock::list < int32_t > free_jobs;
		int64_t queued = 0;
		int64_t finished = 0;
		int32_t busy = 0;

	};

	file_error linux_file_error ( int64_t result );

	file_error linux_path ( const stock::text& path );

	int64_t linux_stamp ( const linux_time& stamp );

	void linux_move_on ( int64_t made, const linux_file_facts& old );

	file_error linux_share_take ( int32_t file, uint32_t access, uint32_t share );

	bool linux_share_held ( int32_t file, int32_t slot );

	bool linux_share_busy ( const char* path, uint32_t access );

	uint32_t linux_share_of ( file_mode mode, file_share share );

	file_error linux_look ( int32_t folder, const char* path, file_facts& out );

	int32_t linux_folder_open ( const char* path, file_error& bad );

	file_error linux_folder_scan ( int32_t folder, stock::list < stock::text >& names );

	file_error linux_watch_add ( watch_state& state, const stock::text& root, const stock::text& relative, bool note_inside, folder_watch& watch, int64_t now );

	void linux_watch_moved ( watch_state& state, const stock::text& from, const stock::text& to );

	void linux_watch_event ( folder_watch& watch, const linux_notify& record, const char* name, int64_t now );

	void linux_watch_flush ( folder_watch& watch, int64_t now );

	bool linux_inside ( const stock::text& path, const stock::text& folder );

}

#endif