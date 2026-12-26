#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "os/threading/threads/threads.h"
#include "content/asking/asking.h"
#include "content/links/links.h"
#include "content/parts/parts.h"
#include "fonts/file/face/face.h"

#define CHECKING_RULES 7
#define CHECKING_LEVELS 3
#define CHECKING_GRAIN 1
#define CHECKING_FILM_FRAMES 4
#define CHECKING_LACKING_MOST 12

namespace content {

	enum class check_rule : int32_t {

		MISSING,
		UNREADABLE,
		LETTERS,
		COPIES,
		APART,
		OWN,
		LACKING

	};

	enum class check_level : int32_t {

		OFF,
		SAY,
		STOP

	};

	struct check_facts {

		const char* name = nullptr;
		const char* title = nullptr;
		const char* tip = nullptr;

	};

	struct check_levels {

		check_level of [ CHECKING_RULES ] = { check_level::SAY, check_level::SAY, check_level::SAY, check_level::OFF, check_level::SAY, check_level::SAY, check_level::SAY };

		bool on ( check_rule rule ) const {

			return of [ static_cast < int32_t > ( rule ) ] != check_level::OFF;

		}

	};

	struct check_finding {

		check_rule rule = check_rule::MISSING;
		stock::text path;
		stock::text words;

	};

	struct check_file {

		int64_t size = -1;
		int64_t modified = 0;
		uint64_t hash = 0;
		uint64_t stamp = 0;
		bool fine = false;
		stock::text why;

	};

	struct check_answer {

		int64_t size = -1;
		int64_t modified = 0;
		uint64_t stamp = 0;
		bool read = false;
		stock::list < asked_note > notes;

	};

	struct check_memory {

		stock::table < stock::text, check_file > files;
		stock::table < stock::text, check_answer > answers;
		int32_t read = 0;
		int32_t asked = 0;

	};

	struct check_run {

		os::thread worker;
		stock::atomic < int32_t > finished;
		stock::text root;
		check_levels levels;
		stock::list < game_part > parts;
		asset_links links;
		check_memory memory;
		stock::list < check_finding > found;
		bool busy = false;
		bool done = false;
		bool fine = false;

		~check_run ( );

	};

	extern const check_facts checking_facts [ CHECKING_RULES ];

	extern const char* const checking_levels [ CHECKING_LEVELS ];

	bool checking_start ( check_run& run, const stock::text& root, const check_levels& levels, const stock::list < game_part >& parts = stock::list < game_part > ( ) );

	bool checking_take ( check_run& run );

	void checking_drop ( check_run& run );

	void checking_work ( void* given );

	int32_t checking_rule_named ( const stock::text& name );

	int32_t checking_level_named ( const stock::text& name );

	void checking_names ( const asset_links& links, const check_levels& levels, stock::list < check_finding >& out );

	void checking_files ( const asset_links& links, const check_levels& levels, check_memory& memory, stock::list < check_finding >& out );

	void checking_own ( const asset_links& links, check_memory& memory, stock::list < check_finding >& out );

	void checking_style ( const asset_links& links, const stock::text& path, stock::list < check_finding >& out );

	void checking_lacking ( const stock::text& path, const stock::text& style, const stock::list < fonts::face >& faces, stock::list < check_finding >& out );

	void checking_apart ( const asset_links& links, const stock::list < game_part >& parts, stock::list < check_finding >& out );

	void checking_run ( const asset_links& links, const check_levels& levels, check_memory& memory, stock::list < check_finding >& out );

	bool checking_spelled ( const stock::text& words, const stock::text& path );

	bool checking_plays ( const stock::text& path, const stock::list < uint8_t >& bytes, stock::text& why );

	bool checking_films ( const stock::text& path, stock::text& why );

	bool checking_opens ( const stock::text& path, asset_kind kind, const stock::list < uint8_t >& bytes, stock::text& why );

	bool checking_wanted ( const link_file& one );

	stock::text checking_styled ( const stock::text& path );

	uint64_t checking_stamp ( const link_file& one );

	void checking_read ( const link_file& one, check_file& out );

	void checking_copies ( const asset_links& links, const check_memory& memory, stock::list < check_finding >& out );

	stock::text checking_said ( int32_t count );

	stock::text checking_words ( const check_finding& one );

	stock::text checking_line ( const check_finding& one, const stock::text& shown );

}