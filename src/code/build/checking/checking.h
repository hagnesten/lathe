#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "code/build/driver/driver.h"
#include "code/reflect/problems/problems.h"
#include "os/process/spawn/spawn.h"

#define CHECKING_STDIN "<stdin>"
#define CHECKING_WAIT 30000000000ll

namespace code {

	struct check_job {

		os::process run;
		stock::text path;
		int32_t version = -1;
		bool running = false;
		int64_t began = 0;

	};

	void checking_arguments ( const build_request& asked, const stock::text& path, stock::list < stock::text >& out );

	bool checking_start ( check_job& job, const stock::text& clang, const build_request& asked, const stock::text& path, const stock::text& letters, int32_t version );

	bool checking_poll ( check_job& job, problems& out );

	void checking_read ( const stock::text& said, const stock::text& path, problems& out );

	bool checking_run ( const stock::text& clang, const build_request& asked, const stock::text& path, const stock::text& letters, problems& out );

}