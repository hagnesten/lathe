#include "content/vaulting/vaulting.h"
#include "content/cooking/cache/cache.h"
#include "content/importing/importing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/essentials/basics/basics.h"
#include "stock/formats/lines/lines.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const char* const content::vaulting_states [ VAULTING_STATES ] = { "here", "missing", "outdated", "changed", "clash" };

content::vault_run::~vault_run ( ) {

	vaulting_drop ( *this );

}

bool content::vaulting_start ( vault_run& run, vault_verb verb, const stock::text& root, const stock::text& place, const stock::list < stock::text >& files ) {

	if ( run.busy )
		return false;

	if ( !( run.root == root ) ) {

		run.marks.clear ( );
		run.syncs.clear ( );

	}

	run.verb = verb;
	run.root = root;
	run.place = place;
	run.files = files;
	run.found.clear ( );
	run.why = stock::text ( );
	run.finished.store ( 0 );
	run.stop.store ( 0 );
	run.coming.stop.store ( 0 );
	run.done.store ( 0 );
	run.total.store ( 0 );
	run.busy = true;

	if ( !run.worker.start ( vaulting_work, &run, os::thread_settings { .name = "lathe vault", .priority = os::thread_priority::LOW } ) )
		vaulting_work ( &run );

	return true;

}

bool content::vaulting_take ( vault_run& run ) {

	if ( !run.busy || run.finished.load ( ) == 0 )
		return false;

	if ( run.worker.started ( ) )
		run.worker.join ( );

	run.busy = false;

	return true;

}

void content::vaulting_stop ( vault_run& run ) {

	run.stop.store ( 1 );
	run.coming.stop.store ( 1 );

}

void content::vaulting_drop ( vault_run& run ) {

	vaulting_stop ( run );

	if ( run.worker.started ( ) )
		run.worker.join ( );

	run.busy = false;
	run.root = stock::text ( );
	run.found.clear ( );
	run.marks.clear ( );
	run.syncs.clear ( );

}

void content::vaulting_work ( void* given ) {

	vault_run& run = *static_cast < vault_run* > ( given );
	int32_t wanted = 0;

	run.synced = false;
	vaulting_syncs_read ( run );
	run.fine = vaulting_look ( run );

	for ( const vault_file& one : run.found )
		wanted += one.why.empty ( ) && vaulting_wanted ( run, one ) ? 1 : 0;

	run.total.store ( wanted );

	if ( run.fine && wanted > 0 && !web_is ( run.place ) && !os::file_is_folder ( run.place ) ) {

		run.why = run.place.empty ( ) ? stock::text ( "the project names no vault; set one in the settings" ) : stock::writer ( ).add ( "the vault " ).add ( run.place ).add ( " is not there" ).take ( );
		run.fine = false;

	}

	if ( run.fine && wanted > 0 && run.verb == vault_verb::PUT && web_is ( run.place ) ) {

		run.why = stock::text ( "a vault on the web can only be read; name its folder to put files in" );
		run.fine = false;

	}

	for ( int32_t i = 0; run.fine && i < run.found.count ( ) && run.stop.load ( ) == 0; i++ ) {

		vault_file& one = run.found [ i ];

		if ( !one.why.empty ( ) || !vaulting_wanted ( run, one ) )
			continue;

		if ( run.verb == vault_verb::GET )
			vaulting_get ( run, one );
		else
			vaulting_put ( run, one );

		run.done.add ( 1 );

	}

	if ( run.synced && !vaulting_syncs_write ( run ) && run.why.empty ( ) )
		run.why = stock::writer ( ).add ( "cannot write " ).add ( stock::path_join ( run.root, VAULTING_RECORD ) ).take ( );

	run.finished.store ( 1 );

}

bool content::vaulting_wanted ( const vault_run& run, const vault_file& one ) {

	if ( run.verb == vault_verb::GET )
		return one.state == vault_state::MISSING || one.state == vault_state::OUTDATED || ( !run.files.empty ( ) && one.state != vault_state::HERE );

	return run.verb == vault_verb::PUT && one.state != vault_state::MISSING && ( one.state == vault_state::CHANGED || !run.files.empty ( ) );

}

bool content::vaulting_asked ( const vault_run& run, const stock::text& path ) {

	if ( run.files.empty ( ) )
		return true;

	for ( const stock::text& one : run.files )
		if ( stock::path_holds ( one, path ) )
			return true;

	return false;

}

int64_t content::vaulting_settled ( int64_t modified ) {

	return os::calendar_now ( ) - modified < VAULTING_FRESH ? 0 : modified;

}

const content::vault_mark* content::vaulting_mark ( vault_run& run, const asset_found& side, const stock::text& path ) {

	const vault_mark* old = run.marks.find ( path );
	sidecar read;
	stock::text why;
	vault_mark made;

	if ( old && old->size == side.size && old->modified == side.modified )
		return old;

	sidecars_load ( path, read, why );
	made.size = side.size;
	made.modified = vaulting_settled ( side.modified );
	made.sum = read.apart;
	made.held = read.apart_size;
	run.marks.set ( path, made );

	return run.marks.find ( path );

}

bool content::vaulting_look ( vault_run& run ) {

	stock::list < asset_found > files;
	stock::group < stock::text > seen;

	if ( !database_walk ( run.root, files ) ) {

		run.why = stock::writer ( ).add ( "cannot walk " ).add ( run.root ).take ( );

		return false;

	}

	for ( int32_t i = 0; i < files.count ( ) && run.stop.load ( ) == 0; i++ ) {

		if ( !files [ i ].sidecar )
			continue;

		stock::text path = sidecars_source ( files [ i ].path );
		const vault_mark* mark = vaulting_asked ( run, path ) ? vaulting_mark ( run, files [ i ], path ) : nullptr;
		bool putting = run.verb == vault_verb::PUT && !run.files.empty ( ) && os::file_exists ( path );

		if ( !mark || ( mark->sum.empty ( ) && !putting ) )
			continue;

		vault_file one;

		one.path = path;
		one.sum = mark->sum;
		one.size = mark->held;
		one.state = vault_state::CHANGED;

		if ( !one.sum.empty ( ) )
			vaulting_judge ( run, one );

		seen.add ( path );
		run.found.push ( stock::move ( one ) );

	}

	for ( const stock::text& path : run.files ) {

		if ( os::file_is_folder ( path ) || seen.has ( path ) )
			continue;

		vault_file one;

		one.path = path;
		one.why = stock::text ( !os::file_exists ( path ) ? "there is no such file" : run.verb == vault_verb::PUT ? "the editor has not taken it in yet, so it has no .asset file to note it in" : "it is not kept in the vault" );
		run.found.push ( stock::move ( one ) );

	}

	return true;

}

void content::vaulting_judge ( vault_run& run, vault_file& one ) {

	os::file_facts facts;
	const vault_sync* last = run.syncs.find ( one.path );
	stock::text now;

	one.state = vault_state::MISSING;

	if ( os::file_look ( one.path, facts ) != os::file_error::NONE )
		return;

	if ( last && last->size == facts.size && last->modified == facts.modified ) {

		now = last->sum;

	} else {

		uint8_t sum [ DOWNLOADS_SUM ];
		int64_t size = 0;

		if ( !download_sum ( one.path, sum, size ) ) {

			one.why = stock::text ( "it cannot be read" );

			return;

		}

		now = download_sum_text ( sum );

	}

	if ( now == one.sum ) {

		one.state = vault_state::HERE;

		if ( !last || last->size != facts.size || last->modified != facts.modified || !( last->sum == now ) )
			vaulting_sync ( run, one );

		return;

	}

	one.state = !last ? vault_state::CLASH : last->sum == now ? vault_state::OUTDATED : last->sum == one.sum ? vault_state::CHANGED : vault_state::CLASH;

}

bool content::vaulting_sync ( vault_run& run, const vault_file& one ) {

	os::file_facts facts;

	if ( os::file_look ( one.path, facts ) != os::file_error::NONE )
		return false;

	run.syncs.set ( one.path, vault_sync { facts.size, vaulting_settled ( facts.modified ), one.sum } );
	run.synced = true;

	return true;

}

void content::vaulting_get ( vault_run& run, vault_file& one ) {

	uint8_t sum [ DOWNLOADS_SUM ];
	stock::text place = vaulting_place ( one.sum );

	if ( !download_sum_read ( one.sum, sum ) ) {

		one.why = stock::text ( "its .asset file names no sum" );

		return;

	}

	if ( one.state == vault_state::CHANGED || one.state == vault_state::CLASH ) {

		stock::text inside;
		stock::path_relative_to ( one.path, run.root, inside );
		stock::text kept = stock::path_join ( stock::path_join ( run.root, VAULTING_REPLACED ), inside );

		cache_ignore ( stock::path_join ( run.root, VAULTING_REPLACED ) );

		if ( !vaulting_copy ( run, one.path, kept, nullptr, one.why ) )
			return;

	}

	if ( web_is ( run.place ) ) {

		run.coming.wanted.address = web_join ( run.place, place );
		run.coming.wanted.path = one.path;
		run.coming.wanted.size = one.size;
		stock::bytes_copy ( run.coming.wanted.sum, sum, DOWNLOADS_SUM );
		run.coming.why = stock::text ( );

		bool came = download_run ( run.coming );

		run.coming.file.close ( );

		if ( !came )
			one.why = run.coming.why.empty ( ) ? stock::text ( "it was stopped" ) : run.coming.why;

	} else {

		stock::text from = stock::path_join ( run.place, place );

		if ( !os::file_exists ( from ) )
			one.why = stock::text ( "the vault does not have it; whoever changed it last has to put it there" );
		else
			vaulting_copy ( run, from, one.path, sum, one.why );

	}

	if ( !one.why.empty ( ) || !vaulting_sync ( run, one ) )
		return;

	one.state = vault_state::HERE;
	one.moved = true;

}

void content::vaulting_put ( vault_run& run, vault_file& one ) {

	uint8_t sum [ DOWNLOADS_SUM ];
	int64_t size = 0;
	int64_t held = 0;
	sidecar side;
	stock::text inside;

	if ( !sidecars_load ( one.path, side, one.why ) )
		return;

	if ( !download_sum ( one.path, sum, size ) || size <= 0 ) {

		one.why = stock::text ( "it is empty or cannot be read" );

		return;

	}

	one.sum = download_sum_text ( sum );
	one.size = size;

	stock::text to = stock::path_join ( run.place, vaulting_place ( one.sum ) );

	if ( ( os::file_size ( to, held ) != os::file_error::NONE || held != size ) && !vaulting_copy ( run, one.path, to, sum, one.why ) )
		return;

	stock::path_relative_to ( one.path, run.root, inside );

	if ( !vaulting_ignore ( run.root, inside ) ) {

		one.why = stock::text ( "cannot write .gitignore in the game's folder" );

		return;

	}

	if ( !( side.apart == one.sum ) || side.apart_size != size ) {

		side.apart = one.sum;
		side.apart_size = size;

		if ( !sidecars_save ( one.path, side, one.why ) )
			return;

	}

	vaulting_sync ( run, one );
	one.moved = true;
	one.state = vault_state::HERE;

}

bool content::vaulting_copy ( vault_run& run, const stock::text& from, const stock::text& to, const uint8_t* sum, stock::text& why ) {

	stock::text coming = stock::writer ( ).add ( to ).add ( DOWNLOADS_ENDING ).take ( );
	os::file in;
	os::file out;
	stock::sha256 made;
	stock::list < uint8_t > held;
	uint8_t got_sum [ DOWNLOADS_SUM ];
	int64_t size = 0;
	int64_t at = 0;

	if ( in.open ( from, os::file_mode::READ ) != os::file_error::NONE || in.size ( size ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( from ).take ( );

		return false;

	}

	if ( !importing_folders ( stock::path_parent ( to ) ) || out.open ( coming, os::file_mode::CREATE ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot write " ).add ( to ).take ( );

		return false;

	}

	held.resize ( VAULTING_CHUNK );

	while ( at < size && run.stop.load ( ) == 0 ) {

		int64_t got = 0;

		if ( in.read_at ( at, held.data ( ), stock::min ( size - at, static_cast < int64_t > ( VAULTING_CHUNK ) ), got ) != os::file_error::NONE || got <= 0 ) {

			why = stock::writer ( ).add ( "cannot read " ).add ( from ).take ( );

			break;

		}

		if ( out.write ( held.data ( ), got ) != os::file_error::NONE ) {

			why = stock::writer ( ).add ( "cannot write " ).add ( to ).add ( "; is the disk full?" ).take ( );

			break;

		}

		made.add ( held.data ( ), got );
		at += got;

	}

	made.finish ( got_sum );

	if ( why.empty ( ) && at < size )
		why = stock::text ( "it was stopped" );

	if ( why.empty ( ) && sum && !stock::bytes_equal ( got_sum, sum, DOWNLOADS_SUM ) )
		why = stock::writer ( ).add ( from ).add ( " is not what its sum says; it is damaged or changed on the way" ).take ( );

	if ( why.empty ( ) && out.flush ( ) != os::file_error::NONE )
		why = stock::writer ( ).add ( "cannot write " ).add ( to ).take ( );

	out.close ( );

	if ( why.empty ( ) && os::file_rename ( coming, to, true ) != os::file_error::NONE )
		why = stock::writer ( ).add ( "cannot replace " ).add ( to ).add ( "; another program may have it open" ).take ( );

	if ( why.empty ( ) )
		return true;

	os::file_remove ( coming );

	return false;

}

stock::text content::vaulting_place ( const stock::text& sum ) {

	return stock::writer ( ).add ( sum.part ( 0, 2 ) ).letter ( '/' ).add ( sum.part ( 2, sum.size ( ) - 2 ) ).take ( );

}

bool content::vaulting_ignore ( const stock::text& root, const stock::text& path ) {

	stock::text file = stock::path_join ( root, VAULTING_IGNORE );
	stock::list < uint8_t > bytes;
	stock::writer line;
	stock::writer out;

	line.letter ( '/' );

	for ( int32_t i = 0; i < path.size ( ); i++ ) {

		char letter = path [ i ];
		bool special = letter == '*' || letter == '?' || letter == '[' || letter == '\\' || ( letter == ' ' && i + 1 == path.size ( ) );

		line.add ( special ? "\\" : "" ).letter ( letter );

	}

	stock::text wanted = line.take ( );

	if ( os::file_exists ( file ) && os::file_load ( file, bytes ) != os::file_error::NONE )
		return false;

	stock::text held ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	for ( int32_t from = 0; from < held.size ( ); ) {

		int32_t end = held.find ( "\n", from );
		int32_t next = end < 0 ? held.size ( ) : end;
		int32_t last = next > from && held [ next - 1 ] == '\r' ? next - 1 : next;

		if ( held.part ( from, last - from ) == wanted )
			return true;

		from = next + 1;

	}

	out.add ( held ).add ( held.empty ( ) || held.ends ( "\n" ) ? "" : "\n" ).add ( wanted ).letter ( '\n' );

	return os::file_replace ( file, out.get ( ), out.size ( ) ) == os::file_error::NONE;

}

void content::vaulting_syncs_read ( vault_run& run ) {

	stock::list < uint8_t > bytes;
	stock::lines_document document;

	if ( !run.syncs.empty ( ) || os::file_load ( stock::path_join ( run.root, VAULTING_RECORD ), bytes ) != os::file_error::NONE )
		return;

	if ( !stock::lines_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), document ) || !stock::lines_heads ( document, "vault" ) )
		return;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		const stock::lines_token* path = stock::lines_token_at ( document, line, 1 );
		const stock::lines_token* size = stock::lines_token_at ( document, line, 2 );
		const stock::lines_token* modified = stock::lines_token_at ( document, line, 3 );
		const stock::lines_token* sum = stock::lines_token_at ( document, line, 4 );

		if ( !stock::lines_word_is ( document, line, 0, "file" ) || !path || !size || !modified || !sum || path->kind != stock::lines_kind::TEXT || !size->whole || !modified->whole || sum->kind != stock::lines_kind::TEXT )
			continue;

		run.syncs.set ( stock::path_join ( run.root, stock::text ( stock::lines_letters ( document, path ), path->text_size ) ), vault_sync { size->integer, modified->integer, stock::text ( stock::lines_letters ( document, sum ), sum->text_size ) } );

	}

}

bool content::vaulting_syncs_write ( const vault_run& run ) {

	stock::lines_writer out;
	stock::text path = stock::path_join ( run.root, VAULTING_RECORD );

	stock::lines_word ( out, "lathe" );
	stock::lines_word ( out, "vault" );
	stock::lines_integer ( out, 1 );
	stock::lines_end ( out );

	for ( int32_t i = 0; i < run.syncs.keys.count ( ); i++ ) {

		const vault_sync& one = run.syncs.values [ i ];
		stock::text inside;

		if ( !stock::path_relative_to ( run.syncs.keys [ i ], run.root, inside ) )
			continue;

		stock::lines_word ( out, "file" );
		stock::lines_text ( out, inside.get ( ), inside.size ( ) );
		stock::lines_integer ( out, one.size );
		stock::lines_integer ( out, one.modified );
		stock::lines_text ( out, one.sum.get ( ), one.sum.size ( ) );
		stock::lines_end ( out );

	}

	if ( !importing_folders ( stock::path_parent ( path ) ) )
		return false;

	cache_ignore ( path );

	return os::file_replace ( path, out.out.get ( ), out.out.size ( ), false ) == os::file_error::NONE;

}