#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "os/threading/threads/threads.h"
#include "code/build/driver/driver.h"
#include "code/reflect/problems/problems.h"

#define ANALYZING_AT_ONCE 4
#define ANALYZING_WAIT 120000000000ll

namespace code {

	struct analysis_run {

		os::thread worker;
		stock::atomic < int32_t > finished;
		stock::text clang;
		build_request asked;
		problems found;
		int32_t files = 0;
		int32_t missed = 0;
		bool busy = false;

		~analysis_run ( );

	};

	bool analyzing_prepare ( analysis_run& run, const stock::text& module, stock::text& why );

	bool analyzing_start ( analysis_run& run );

	bool analyzing_take ( analysis_run& run );

	stock::text analyzing_said ( const analysis_run& run );

	void analyzing_work ( void* given );

	void analyzing_arguments ( const build_request& asked, const stock::text& path, stock::list < stock::text >& out );

	void analyzing_read ( const stock::text& said, problems& out );

	void analyzing_join ( const problems& from, problems& into );

}