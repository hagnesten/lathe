#pragma once

#include "base/types/types.h"
#include "base/list/list.h"
#include "base/text/text.h"

namespace proof {

	struct check {

		base::list < base::text > failures;

		bool expect ( bool passed, const char* what );

		bool same ( int64_t got, int64_t wanted, const char* what );

		bool same ( const base::text& got, const char* wanted, const char* what );

		bool close ( double got, double wanted, double slack, const char* what );

	};

	typedef void ( *test ) ( check& report );

	struct entry {

		const char* name = "";
		test run = nullptr;

	};

	struct suite {

		base::list < entry > entries;

		void add ( const char* name, test run );

	};

}