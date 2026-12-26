#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "content/kinds/kinds.h"

#define LINKS_FILE_MOST 0x10000000
#define LINKS_WORDS_MOST 512
#define LINKS_ENDING_MOST 9
#define LINKS_CUE_MOST 64
#define LINKS_GRAIN 4
#define LINKS_CUES "sounds"

namespace content {

	enum class link_role : uint8_t {

		NONE,
		ASSET,
		PART,
		DATA,
		CODE,
		OTHER

	};

	struct link_mention {

		stock::text words;
		bool quoted = false;
		bool cue = false;

	};

	struct link_file {

		stock::text path;
		asset_kind kind = asset_kind::NONE;
		link_role role = link_role::NONE;
		int64_t size = 0;
		int64_t modified = 0;
		bool binary = false;
		stock::list < link_mention > mentions;
		stock::list < int32_t > uses;
		stock::list < int32_t > users;
		stock::list < stock::text > missing;
		bool reached = false;

	};

	struct asset_links {

		stock::text root;
		stock::list < link_file > files;
		stock::table < stock::text, int32_t > places;
		int32_t read = 0;

	};

	bool links_scan ( asset_links& links, const stock::text& root );

	link_role links_own ( const stock::text& ending );

	bool links_reserved ( const stock::text& ending );

	link_role links_role ( const stock::text& path );

	bool links_names ( const link_file& one );

	bool links_ending ( const stock::text& ending );

	bool links_written ( const link_file& from, const stock::text& words );

	stock::text links_key ( const stock::text& path );

	void links_read ( link_file& one );

	void links_frames ( link_file& one, const stock::list < uint8_t >& bytes );

	bool links_span ( const uint8_t* bytes, int64_t size, int64_t& at, int64_t& from, int64_t& end );

	void links_mentions ( const uint8_t* bytes, int64_t size, bool code, stock::list < link_mention >& out );

	stock::text links_side ( const uint8_t* bytes, int64_t size, const stock::text& picture );

	void links_cues ( const uint8_t* bytes, int64_t size, stock::list < link_mention >& out );

	bool links_plain ( uint8_t letter );

	bool links_letter ( uint8_t letter );

	bool links_cut ( char letter );

	stock::text links_unescape ( const stock::text& words );

	int32_t links_find ( const asset_links& links, const stock::text& path );

	void links_resting ( const asset_links& links, const stock::text& path, stock::list < stock::text >& out );

	int32_t links_resolve ( const asset_links& links, const link_file& from, const link_mention& mention );

	void links_use ( asset_links& links, int32_t user, int32_t used );

	void links_use_folder ( asset_links& links, int32_t user, const stock::text& words );

	bool links_rooted ( const link_file& one );

	int32_t links_resolve_words ( const asset_links& links, const link_file& from, const stock::text& words, int32_t& start, bool& beside );

	void links_join ( asset_links& links );

	void links_reach ( asset_links& links );

	bool links_unused ( const link_file& one );

}