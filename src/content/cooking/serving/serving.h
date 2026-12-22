#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"
#include "os/threading/locks/locks.h"
#include "content/settings/cuts/cuts.h"
#include "content/settings/defaults/defaults.h"

#define SERVING_LOOK_AGAIN 30000000000ll

namespace content {

	struct served_root {

		stock::text root;
		stock::text shared;
		int32_t users = 0;

	};

	struct served_roots {

		os::shared_lock lock;
		stock::list < served_root >* list = nullptr;
		stock::atomic < int32_t > cooked;
		stock::atomic < int32_t > reused;
		stock::atomic < int32_t > fetched;
		stock::atomic < int32_t > away;
		stock::atomic < int64_t > looked;

	};

	struct serving_hold {

		stock::text root;

		serving_hold ( ) = default;
		serving_hold ( const serving_hold& ) = delete;
		serving_hold& operator = ( const serving_hold& ) = delete;
		~serving_hold ( );

		void open ( const stock::text& folder, const stock::text& shared = stock::text ( ) );

		void close ( );

	};

	extern served_roots serving_now;

	void serving_share ( const stock::text& root, const stock::text& shared );

	bool serving_found ( const stock::text& path, served_root& out );

	bool serving_root ( const stock::text& path, stock::text& out );

	bool serving_words ( const stock::text& root, const stock::text& whole, asset_kind kind, stock::list < settled_setting >& settled, sound_cut& cut, stock::text& words );

	bool serving_there ( const stock::text& shared );

	bool serving_make ( const stock::list < uint8_t >& from, asset_kind kind, const stock::list < settled_setting >& settled, const sound_cut& cut, stock::list < uint8_t >& out );

	bool serving_cooks ( asset_kind kind );

	bool serving_settled ( const stock::text& path, stock::list < settled_setting >& out );

	bool serving_changes ( const stock::text& path );

	os::file_error serving_load ( const stock::text& path, stock::list < uint8_t >& out );

}