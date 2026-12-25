#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"
#include "os/threading/locks/locks.h"
#include "content/packs/reading/reading.h"

namespace content {

	struct mounted_folder {

		stock::text root;
		stock::list < billet* > billets;
		int32_t own = 0;

	};

	struct mounted_folders {

		os::shared_lock lock;
		stock::list < mounted_folder* >* list = nullptr;

	};

	extern mounted_folders mounting_now;

	bool mounting_add ( const stock::text& root, const stock::text& path, stock::text& why, const stock::text& part = stock::text ( ), bool extra = false );

	void mounting_drop ( const stock::text& root );

	const billet_entry* mounting_inside ( const mounted_folder& folder, const stock::text& path, const billet*& from );

	const billet_entry* mounting_find ( const stock::text& path, const billet*& from );

	void mounting_entries ( const stock::text& root, stock::list < billet_entry >& out );

	os::file_error mounting_load ( const stock::text& path, stock::list < uint8_t >& out, stock::text* why = nullptr );

	os::file_error mounting_size ( const stock::text& path, int64_t& out );

	bool mounting_print ( const stock::text& path, uint64_t& hash, int64_t& size );

	bool mounting_fits ( const stock::text& path, int64_t most, const char* what, stock::text& why );

	bool mounting_exists ( const stock::text& path );

	bool mounting_holds ( const stock::text& path );

	bool mounting_fetch ( const stock::text& path, const char* kind, int64_t most, stock::list < uint8_t >& out, stock::text& why, const char* named = nullptr );

}