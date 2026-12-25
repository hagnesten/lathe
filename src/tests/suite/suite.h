#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define SUITE_PATIENCE 120000000000ll

#ifdef LATHE_FULL
#define SUITE_TIMES true
#else
#define SUITE_TIMES false
#endif

namespace tests {

	struct check {

		stock::list < stock::text > failures;
		stock::text skipped;
		bool asked = false;

		void skip ( const char* why );

		bool expect ( bool passed, const char* what );

		bool same ( int64_t got, int64_t wanted, const char* what );

		bool same ( const stock::text& got, const char* wanted, const char* what );

		bool close ( double got, double wanted, double slack, const char* what );

	};

	typedef void ( *test ) ( check& report );

	struct entry {

		const char* name = "";
		test run = nullptr;
		bool timed = false;

	};

	struct suite {

		stock::list < entry > entries;

		void add ( const char* name, test run );

		void add_timed ( const char* name, test run );

	};

	extern check* check_now;

	void skip_now ( const char* why );

}