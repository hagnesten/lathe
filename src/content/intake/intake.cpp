#include "content/intake/intake.h"
#include "content/cooking/cache/cache.h"
#include "stock/strings/paths/paths.h"

content::intake::~intake ( ) {

	worker.join ( );

}

void content::intake_ask ( intake& run, const stock::text& root, const stock::list < stock::text >& files, const stock::text& folder, import_clash clash, bool code ) {

	if ( files.empty ( ) && !run.waiting.empty ( ) && run.waiting.back ( ).root == root )
		return;

	intake_order made;

	made.root = root;
	made.files = files;
	made.folder = folder;
	made.clash = clash;
	made.code = code;
	run.waiting.push ( stock::move ( made ) );

}

bool content::intake_next ( intake& run ) {

	if ( run.busy || run.waiting.empty ( ) )
		return false;

	run.order = stock::move ( run.waiting [ 0 ] );
	run.waiting.remove ( 0 );
	run.finished.store ( 0 );
	run.progress.done.store ( 0 );
	run.progress.total.store ( 0 );
	run.brought.clear ( );
	run.why = stock::text ( );
	run.busy = true;

	os::thread_settings how;

	how.name = "lathe intake";

	if ( !run.worker.start ( intake_work, &run, how ) )
		intake_work ( &run );

	return true;

}

bool content::intake_take ( intake& run ) {

	if ( !run.busy || run.finished.load ( ) == 0 )
		return false;

	run.worker.join ( );
	run.busy = false;

	return true;

}

void content::intake_drop ( intake& run ) {

	run.worker.join ( );
	run.waiting.clear ( );
	run.base = asset_database ( );
	run.links = asset_links ( );
	run.busy = false;

}

void content::intake_work ( void* given ) {

	intake& run = *static_cast < intake* > ( given );

	import_site site = { run.order.root, &run.base, run.order.clash, run.order.code, run.plain, run.plain_given };

	if ( !run.order.files.empty ( ) )
		importing_files ( run.order.files, run.order.folder, run.brought, &run.progress, &site );

	if ( run.base.records.empty ( ) )
		cache_trim ( stock::path_join ( run.order.root, CACHE_FOLDER ), CACHE_BYTES_MOST );

	run.fine = database_scan ( run.base, run.order.root, run.scan, run.why );
	links_scan ( run.links, run.order.root );
	run.finished.store ( 1 );

}