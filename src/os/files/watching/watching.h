#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"

#define WATCHING_SETTLE 100000000ll
#define WATCHING_BUFFER 65536

namespace os {

	enum class watch_change : int32_t {

		CREATED,
		CHANGED,
		REMOVED,
		RENAMED,
		OVERFLOW

	};

	struct watch_event {

		watch_change change = watch_change::CHANGED;
		stock::text path;
		stock::text old_path;

	};

	struct watch_pending {

		watch_event event;
		int64_t last = 0;

	};

	struct watch_state;

	struct folder_watch {

		watch_state* state = nullptr;
		stock::text root;
		stock::list < watch_pending > pending;
		int64_t settle = WATCHING_SETTLE;

		folder_watch ( ) = default;

		folder_watch ( const folder_watch& ) = delete;

		~folder_watch ( );

		folder_watch& operator = ( const folder_watch& ) = delete;

		file_error start ( const stock::text& path );

		file_error poll ( stock::list < watch_event >& out );

		void stop ( );

		bool watching ( ) const;

		void note ( watch_change change, const stock::text& path, int64_t now );

		void note_rename ( const stock::text& from, const stock::text& to, int64_t now );

		int32_t find ( const stock::text& path ) const;

	};

	const char* watch_change_name ( watch_change change );

}