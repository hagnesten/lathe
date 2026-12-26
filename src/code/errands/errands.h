#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "sdk/lathe/lathe.h"

namespace code {

	struct errand_ask {

		stock::text name;
		lathe::errand_kind kind = lathe::errand_kind::NUMBER;
		stock::text fallback;
		bool required = true;

	};

	struct errand {

		stock::text name;
		stock::text title;
		stock::text tip;
		stock::text menu;
		stock::text keys;
		stock::list < errand_ask > asks;
		stock::list < stock::text > parts;
		void ( *run ) ( lathe::desk& at, const lathe::errand_value* given ) = nullptr;
		void ( *build ) ( lathe::desk& at, const void* const* parts ) = nullptr;
		void ( *show ) ( lathe::pane& at, const void* const* parts ) = nullptr;
		void ( *aims ) ( lathe::aim& at ) = nullptr;
		const void* owner = nullptr;

	};

	struct errand_shelf {

		stock::list < errand >* list = nullptr;
		int64_t changes = 0;

	};

	extern errand_shelf errands_now;

	bool errands_add ( const lathe::errand_info& info, const void* owner );

	void errands_drop ( const void* owner );

	const errand* errands_find ( const stock::text& name );

	int32_t errands_count ( );

	const errand* errands_at ( int32_t index );

	int64_t errands_changes ( );

}