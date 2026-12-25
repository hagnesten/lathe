#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/files/files/files.h"
#include "os/threading/locks/locks.h"
#include "content/borrowing/borrowing.h"
#include "content/cooking/cache/cache.h"
#include "content/cooking/noting/noting.h"
#include "content/cooking/spelling/spelling.h"
#include "content/depot/courier/courier.h"
#include "content/settings/cuts/cuts.h"
#include "content/settings/defaults/defaults.h"

#define SERVING_LOOK_AGAIN 30000000000ll

namespace content {

	struct served_root {

		stock::text root;
		stock::text shared;
		int32_t users = 0;
		stock::text strings;

	};

	struct served_roots {

		os::shared_lock lock;
		stock::list < served_root >* list = nullptr;
		spelled_letters* spelled = nullptr;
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

	void serving_speak ( const stock::text& root, const stock::text& strings );

	void serving_spell ( const stock::text& root, stock::list < settled_setting >& settled );

	bool serving_found ( const stock::text& path, served_root& out );

	bool serving_root ( const stock::text& path, stock::text& out );

	bool serving_words ( const stock::text& root, const stock::text& whole, asset_kind kind, stock::list < settled_setting >& settled, sound_cut& cut, stock::text& words );

	bool serving_there ( const served_root& found );

	bool serving_answered ( courier_said said );

	bool serving_make ( const stock::list < uint8_t >& from, asset_kind kind, const stock::list < settled_setting >& settled, const sound_cut& cut, stock::list < uint8_t >& out, stock::text& why );

	bool serving_cooks ( asset_kind kind );

	bool serving_settled ( const stock::text& path, stock::list < settled_setting >& out );

	bool serving_changes ( const stock::text& path );

	bool serving_kept ( const served_root& found, const cache_key& key, stock::list < uint8_t >& made, noted_file& note );

	void serving_keep ( const served_root& found, const cache_key& key, const stock::list < uint8_t >& made, const noted_file& note );

	void serving_borrow ( const borrowed_program& by, const stock::text& path, const served_root& found, const cache_key& key, stock::list < uint8_t >& made, noted_file& note, stock::text& why );

	bool serving_turn ( const stock::text& path, stock::list < uint8_t >& bytes, stock::text& why );

	os::file_error serving_load ( const stock::text& path, stock::list < uint8_t >& out, stock::text* why = nullptr );

}