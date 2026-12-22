#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/kinds/kinds.h"
#include "os/threading/locks/locks.h"

#define NOTING_MOST 1024

namespace content {

	enum class noted_how : int32_t {

		MADE,
		KEPT,
		SHARED,
		FAILED

	};

	struct noted_file {

		stock::text path;
		asset_kind kind = asset_kind::NONE;
		noted_how how = noted_how::MADE;
		int64_t took = 0;
		int64_t from = 0;
		int64_t to = 0;
		stock::text words;

	};

	struct noted_files {

		os::shared_lock lock;
		stock::list < noted_file >* list = nullptr;
		int64_t count = 0;

	};

	extern noted_files noting_now;

	const char* noting_name ( noted_how how );

	void noting_add ( const noted_file& one );

	int64_t noting_since ( int64_t from, stock::list < noted_file >& out );

	void noting_clear ( );

	stock::text noting_line ( const noted_file& one, const stock::text& shown );

}