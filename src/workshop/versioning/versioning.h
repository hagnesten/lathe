#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "os/process/spawn/spawn.h"

#define VERSIONING_WAIT 120000000000ll
#define VERSIONING_QUICK 10000000000ll
#define VERSIONING_DIFF_MOST 5000
#define VERSIONING_JOB_NONE 0
#define VERSIONING_JOB_TOP 1
#define VERSIONING_JOB_STATUS 2
#define VERSIONING_JOB_DIFF 3
#define VERSIONING_JOB_COMMAND 4
#define VERSIONING_REFRESH 3000000000ll

namespace workshop {

	enum class git_end : int32_t {

		FINE,
		REFUSED,
		LATE,
		UNSTARTED

	};

	struct change_file {

		stock::text path;
		stock::text from;
		char staged = ' ';
		char worked = ' ';

	};

	struct change_step {

		int32_t kind = VERSIONING_JOB_COMMAND;
		stock::list < stock::text > arguments;
		stock::text doing;

	};

	struct changes_state {

		stock::text git;
		stock::text folder;
		stock::text top;
		bool looked = false;
		bool found = false;
		bool repository = false;
		stock::text branch;
		stock::text upstream;
		int32_t ahead = 0;
		int32_t behind = 0;
		bool born = true;
		stock::list < change_file > files;
		stock::text message;
		stock::text picked;
		bool picked_staged = false;
		stock::list < stock::text > diff;
		stock::text problem;
		stock::text said;
		stock::text doing;
		os::process job;
		int32_t job_kind = VERSIONING_JOB_NONE;
		stock::list < change_step > queue;
		int64_t checked = 0;
		int32_t serial = 0;

	};

	bool versioning_find_git ( stock::text& out );

	void versioning_open ( changes_state& state, const stock::text& folder );

	void versioning_settings ( const changes_state& state, const stock::list < stock::text >& arguments, os::spawn_settings& out );

	git_end versioning_ask ( const changes_state& state, const stock::list < stock::text >& arguments, stock::text& said, stock::text& why, int64_t wait = VERSIONING_WAIT, int32_t* code = nullptr );

	bool versioning_run ( const changes_state& state, const stock::list < stock::text >& arguments, stock::text& said, stock::text& why, int64_t wait = VERSIONING_WAIT );

	void versioning_queue ( changes_state& state, int32_t kind, const stock::list < stock::text >& arguments, const char* doing );

	void versioning_refresh ( changes_state& state );

	void versioning_show_diff ( changes_state& state, const stock::text& path, bool staged );

	bool versioning_poll ( changes_state& state );

	void versioning_finish ( changes_state& state, int32_t kind, bool fine, const stock::text& said, const stock::text& error );

	bool versioning_parse_status ( const stock::text& said, changes_state& into );

	void versioning_parse_branch ( const stock::text& header, changes_state& into );

	void versioning_parse_diff ( const stock::text& said, stock::list < stock::text >& out );

	int32_t versioning_count ( const changes_state& state, bool staged );

	bool versioning_staged ( const change_file& one );

	bool versioning_worked ( const change_file& one );

	char versioning_mark ( const change_file& one, bool staged );

	void versioning_words ( stock::list < stock::text >& out, const char* first, const char* second = nullptr, const char* third = nullptr, const char* fourth = nullptr );

}