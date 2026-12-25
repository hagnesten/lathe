#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/sha/sha.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"
#include "program/shadowing/shadowing.h"

#define REUSING_FORMAT "lathe reuse 2"
#define REUSING_LISTS 4
#define REUSING_ASK '?'
#define REUSING_PROGRAM "clang-cl.exe"
#define REUSING_READY "--ready"
#define REUSING_COMPILER "compiler.txt"
#define REUSING_LISTING "listing.txt"
#define REUSING_NAMES "names"
#define REUSING_OBJECTS "objects"
#define REUSING_ROOM ( 1ll << 30 )
#define REUSING_NAMES_ROOM ( 64ll << 20 )
#define REUSING_MARGIN 50000000ll
#define REUSING_TRACKER "FileTracker64.dll"
#define REUSING_TRACKER_STOPS "SuspendTracking"
#define REUSING_TRACKER_GOES_ON "ResumeTracking"

namespace program {

	struct reusing_job {

		stock::text compiler;
		stock::list < stock::text > given;
		stock::list < stock::text > options;
		stock::text output;
		stock::text header;
		stock::text begun;
		stock::list < stock::text > names;
		stock::list < uint8_t > lines;
		stock::text source;
		shadowing shadows;
		bool silent = false;

	};

	struct reusing_unseen {

		reusing_unseen ( );

		reusing_unseen ( const reusing_unseen& ) = delete;

		reusing_unseen& operator = ( const reusing_unseen& ) = delete;

		~reusing_unseen ( );

	};

	void reusing_track ( const char* asked );

	bool reusing_load ( const stock::text& path, stock::list < uint8_t >& out );

	bool reusing_asked ( );

	int32_t reusing_fail ( const char* why );

	int32_t reusing_run ( const stock::list < stock::text >& arguments );

	int32_t reusing_ready ( const stock::text& folder, const stock::text& compiler );

	bool reusing_listing ( const stock::text& root, stock::text& out );

	void reusing_trim ( const stock::text& folder, int64_t room );

	bool reusing_response ( const stock::text& path, stock::list < stock::text >& out );

	bool reusing_read ( reusing_job& job );

	bool reusing_begin ( const stock::text& folder, reusing_job& job );

	void reusing_put ( stock::sha256& into, const stock::text& words );

	bool reusing_put_file ( stock::sha256& into, const stock::text& path );

	bool reusing_header ( const stock::text& path, stock::text& out );

	stock::text reusing_finish ( stock::sha256& from );

	void reusing_names ( const char* letters, int32_t amount, stock::list < stock::text >& out );

	bool reusing_names_load ( const stock::text& path, reusing_job& job );

	void reusing_name_write ( stock::writer& out, const stock::text& name );

	stock::text reusing_names_write ( const reusing_job& job );

	stock::text reusing_place ( const stock::text& listed, int32_t which );

	void reusing_names_add ( const stock::text& listed, const reusing_job& job );

	bool reusing_scan ( reusing_job& job );

	bool reusing_find ( const stock::text& listed, const stock::text& objects, reusing_job& job );

	bool reusing_settled ( const reusing_job& job, const stock::text& root, int64_t since );

	bool reusing_key ( const reusing_job& job, stock::text& out );

	bool reusing_keep ( const stock::text& kept, const stock::text& output );

	bool reusing_take ( const stock::text& kept, const stock::text& output );

	int32_t reusing_compile ( reusing_job& job );

}