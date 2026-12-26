#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "os/threading/threads/threads.h"
#include "content/database/database.h"
#include "content/fetching/downloads/downloads.h"
#include "content/sidecars/sidecars.h"

#define VAULTING_STATES 5
#define VAULTING_CHUNK 1048576
#define VAULTING_FRESH 2000000000ll
#define VAULTING_RECORD ".lathe/vault.lines"
#define VAULTING_REPLACED ".lathe/replaced"
#define VAULTING_IGNORE ".gitignore"

namespace content {

	enum class vault_state : int32_t {

		HERE,
		MISSING,
		OUTDATED,
		CHANGED,
		CLASH

	};

	enum class vault_verb : int32_t {

		LOOK,
		GET,
		PUT

	};

	struct vault_sync {

		int64_t size = 0;
		int64_t modified = 0;
		stock::text sum;

	};

	struct vault_mark {

		int64_t size = 0;
		int64_t modified = 0;
		stock::text sum;
		int64_t held = 0;

	};

	struct vault_file {

		stock::text path;
		stock::text sum;
		int64_t size = 0;
		vault_state state = vault_state::HERE;
		bool moved = false;
		stock::text why;

	};

	struct vault_run {

		os::thread worker;
		stock::atomic < int32_t > finished;
		stock::atomic < int32_t > stop;
		stock::atomic < int32_t > done;
		stock::atomic < int32_t > total;
		vault_verb verb = vault_verb::LOOK;
		stock::text root;
		stock::text place;
		stock::list < stock::text > files;
		stock::list < vault_file > found;
		stock::table < stock::text, vault_mark > marks;
		stock::table < stock::text, vault_sync > syncs;
		download coming;
		stock::text why;
		bool synced = false;
		bool quiet = false;
		bool busy = false;
		bool fine = false;

		~vault_run ( );

	};

	extern const char* const vaulting_states [ VAULTING_STATES ];

	bool vaulting_start ( vault_run& run, vault_verb verb, const stock::text& root, const stock::text& place, const stock::list < stock::text >& files );

	bool vaulting_take ( vault_run& run );

	void vaulting_stop ( vault_run& run );

	void vaulting_drop ( vault_run& run );

	void vaulting_work ( void* given );

	bool vaulting_look ( vault_run& run );

	bool vaulting_asked ( const vault_run& run, const stock::text& path );

	int64_t vaulting_settled ( int64_t modified );
	const vault_mark* vaulting_mark ( vault_run& run, const asset_found& side, const stock::text& path );

	void vaulting_judge ( vault_run& run, vault_file& one );

	bool vaulting_sync ( vault_run& run, const vault_file& one );

	bool vaulting_wanted ( const vault_run& run, const vault_file& one );

	void vaulting_get ( vault_run& run, vault_file& one );

	void vaulting_put ( vault_run& run, vault_file& one );

	bool vaulting_copy ( vault_run& run, const stock::text& from, const stock::text& to, const uint8_t* sum, stock::text& why );

	stock::text vaulting_place ( const stock::text& sum );

	bool vaulting_ignore ( const stock::text& root, const stock::text& path );

	void vaulting_syncs_read ( vault_run& run );

	bool vaulting_syncs_write ( const vault_run& run );

}