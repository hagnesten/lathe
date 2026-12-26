#include "content/cooking/serving/serving.h"
#include "content/cooking/letters/letters.h"
#include "content/cooking/pictures/pictures.h"
#include "content/cooking/sounds/sounds.h"
#include "content/following/following.h"
#include "content/teaching/teaching.h"
#include "fonts/web/opening/opening.h"
#include "os/time/clock/clock.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit content::served_roots content::serving_now;

content::serving_hold::~serving_hold ( ) {

	close ( );

}

void content::serving_hold::open ( const stock::text& folder, const stock::text& shared ) {

	close ( );

	if ( folder.empty ( ) )
		return;

	root = stock::path_normalize ( folder );

	os::write_hold hold ( serving_now.lock );

	if ( !serving_now.list )
		serving_now.list = stock::create < stock::list < served_root > > ( stock::memory_tag::ASSETS );

	for ( served_root& one : *serving_now.list ) {

		if ( !( one.root == root ) )
			continue;

		one.users++;

		if ( !shared.empty ( ) )
			one.shared = shared;

		return;

	}

	serving_now.list->push ( served_root { root, shared, 1 } );

}

void content::serving_hold::close ( ) {

	if ( root.empty ( ) )
		return;

	os::write_hold hold ( serving_now.lock );

	for ( int32_t i = serving_now.list->count ( ) - 1; i >= 0; i-- )
		if ( ( *serving_now.list ) [ i ].root == root && --( *serving_now.list ) [ i ].users == 0 )
			serving_now.list->remove ( i );

	root = stock::text ( );

	if ( !serving_now.list->empty ( ) )
		return;

	stock::destroy ( serving_now.list );
	serving_now.list = nullptr;

	if ( serving_now.spelled )
		stock::destroy ( serving_now.spelled );

	serving_now.spelled = nullptr;
	noting_clear ( );
	courier_close ( );

}

void content::serving_share ( const stock::text& root, const stock::text& shared ) {

	stock::text whole = stock::path_normalize ( root );

	os::write_hold hold ( serving_now.lock );

	serving_now.looked.store ( 0 );

	for ( int32_t i = 0; serving_now.list && i < serving_now.list->count ( ); i++ )
		if ( ( *serving_now.list ) [ i ].root == whole )
			( *serving_now.list ) [ i ].shared = shared;

}

void content::serving_speak ( const stock::text& root, const stock::text& strings ) {

	stock::text whole = stock::path_normalize ( root );

	os::write_hold hold ( serving_now.lock );

	for ( int32_t i = 0; serving_now.list && i < serving_now.list->count ( ); i++ )
		if ( ( *serving_now.list ) [ i ].root == whole )
			( *serving_now.list ) [ i ].strings = strings;

}

void content::serving_spell ( const stock::text& root, stock::list < settled_setting >& settled ) {

	int32_t letters = -1;
	int32_t also = -1;
	stock::text folder;

	for ( int32_t i = 0; i < settled.count ( ); i++ ) {

		stock::text name ( settled [ i ].rule->name );

		if ( name == "letters" && settled [ i ].value == LETTERS_GAME )
			letters = i;
		else if ( name == "also" )
			also = i;

	}

	if ( letters < 0 )
		return;

	os::write_hold hold ( serving_now.lock );

	for ( int32_t i = 0; serving_now.list && i < serving_now.list->count ( ); i++ )
		if ( ( *serving_now.list ) [ i ].root == root )
			folder = ( *serving_now.list ) [ i ].strings;

	if ( folder.empty ( ) ) {

		settled [ letters ].value = stock::text ( "all" );

		if ( also >= 0 )
			settled [ also ].value = stock::text ( );

		return;

	}

	if ( !serving_now.spelled )
		serving_now.spelled = stock::create < spelled_letters > ( stock::memory_tag::ASSETS );

	spelling_look ( folder, *serving_now.spelled );

	if ( also >= 0 )
		settled [ also ].value = stock::writer ( ).add ( settled [ also ].value ).add ( serving_now.spelled->letters ).take ( );
	else
		settled.push ( settled_setting { known_find ( asset_kind::FONT, "also" ), serving_now.spelled->letters, settled [ letters ].from } );

}

bool content::serving_found ( const stock::text& path, served_root& out ) {

	os::read_hold hold ( serving_now.lock );

	for ( int32_t i = 0; serving_now.list && i < serving_now.list->count ( ); i++ ) {

		if ( !stock::path_holds ( ( *serving_now.list ) [ i ].root, path ) )
			continue;

		out = ( *serving_now.list ) [ i ];

		return true;

	}

	return false;

}

bool content::serving_root ( const stock::text& path, stock::text& out ) {

	served_root found;

	if ( !serving_found ( path, found ) )
		return false;

	out = found.root;

	return true;

}

bool content::serving_answered ( courier_said said ) {

	if ( said != courier_said::AWAY && said != courier_said::REFUSED )
		return true;

	serving_now.away.store ( 1 );
	serving_now.looked.store ( os::clock_now ( ) );

	return false;

}

bool content::serving_there ( const served_root& found ) {

	int64_t now = os::clock_now ( );

	if ( found.shared.empty ( ) )
		return false;

	if ( serving_now.looked.load ( ) == 0 || now - serving_now.looked.load ( ) > SERVING_LOOK_AGAIN ) {

		serving_now.away.store ( speaking_is ( found.shared ) || os::file_is_folder ( found.shared ) ? 0 : 1 );
		serving_now.looked.store ( now );

	}

	return serving_now.away.load ( ) == 0;

}

bool content::serving_make ( const stock::list < uint8_t >& from, asset_kind kind, const stock::list < settled_setting >& settled, const sound_cut& cut, stock::list < uint8_t >& out, stock::text& why ) {

	if ( kind == asset_kind::FONT )
		return letters_cook ( from.data ( ), from.count ( ), settled, out, why );

	return kind == asset_kind::PICTURE ? pictures_cook ( from.data ( ), from.count ( ), settled, out, why ) : sounds_cook ( from.data ( ), from.count ( ), settled, cut, out, why );

}

bool content::serving_words ( const stock::text& root, const stock::text& whole, asset_kind kind, stock::list < settled_setting >& settled, sound_cut& cut, stock::text& words ) {

	defaults_settle ( root, whole, kind, settled );

	if ( kind == asset_kind::SOUND )
		cuts_load ( whole, cut );

	if ( kind == asset_kind::FONT )
		serving_spell ( root, settled );

	words = stock::writer ( ).add ( defaults_words ( settled ) ).add ( cuts_words ( cut ) ).take ( );

	return !words.empty ( );

}

bool content::serving_cooks ( asset_kind kind ) {

	return kind == asset_kind::PICTURE || kind == asset_kind::SOUND || kind == asset_kind::FONT;

}

bool content::serving_settled ( const stock::text& path, stock::list < settled_setting >& out ) {

	stock::text loose;
	stock::text whole = stock::path_normalize ( following_place ( path, loose ) ? loose : path );
	asset_kind kind = kinds_of ( path );
	sound_cut cut;
	stock::text root;
	stock::text words;

	out.clear ( );

	return known_has ( kind ) && serving_root ( whole, root ) && serving_words ( root, whole, kind, out, cut, words );

}

bool content::serving_changes ( const stock::text& path ) {

	stock::list < settled_setting > settled;

	stock::text ending = stock::path_extension ( path );

	if ( borrowing_of ( path ) || stock::equal_folded ( ending.get ( ), "woff" ) || stock::equal_folded ( ending.get ( ), "woff2" ) )
		return true;

	return kinds_built ( ending ) == asset_kind::NONE ? teaching_kind ( ending ) != asset_kind::NONE : serving_cooks ( kinds_of ( path ) ) && serving_settled ( path, settled );

}

bool content::serving_kept ( const served_root& found, const cache_key& key, stock::list < uint8_t >& made, noted_file& note ) {

	note.how = noted_how::KEPT;

	if ( found.root.empty ( ) )
		return false;

	if ( cache_load ( stock::path_join ( found.root, CACHE_FOLDER ), key, made ) )
		return true;

	note.how = noted_how::SHARED;

	if ( !serving_there ( found ) )
		return false;

	if ( !speaking_is ( found.shared ) )
		return cache_load ( found.shared, key, made );

	courier_said said = courier_take ( found.shared, found.root, key, made );

	return serving_answered ( said ) && said == courier_said::FINE;

}

void content::serving_keep ( const served_root& found, const cache_key& key, const stock::list < uint8_t >& made, const noted_file& note ) {

	if ( note.how == noted_how::KEPT )
		serving_now.reused.add ( 1 );

	if ( note.how == noted_how::SHARED )
		serving_now.fetched.add ( 1 );

	if ( note.how == noted_how::MADE )
		serving_now.cooked.add ( 1 );

	if ( found.root.empty ( ) )
		return;

	stock::text folder = stock::path_join ( found.root, CACHE_FOLDER );

	if ( note.how != noted_how::KEPT && cache_save ( folder, key, made ) )
		cache_ignore ( folder );

	if ( note.how != noted_how::MADE || !serving_there ( found ) )
		return;

	if ( speaking_is ( found.shared ) )
		serving_answered ( courier_put ( found.shared, found.root, key, made ) );
	else
		cache_save ( found.shared, key, made );

}

void content::serving_borrow ( const borrowed_program& by, const stock::text& path, const served_root& found, const cache_key& key, stock::list < uint8_t >& made, noted_file& note, stock::text& why ) {

	os::lock_hold hold ( borrowing_now.turn );

	if ( !found.root.empty ( ) && cache_load ( stock::path_join ( found.root, CACHE_FOLDER ), key, made ) ) {

		note.how = noted_how::KEPT;

		return;

	}

	note.how = borrowing_turn ( by, path, made, why ) ? noted_how::MADE : noted_how::FAILED;

	if ( note.how == noted_how::MADE && !found.root.empty ( ) )
		cache_save ( stock::path_join ( found.root, CACHE_FOLDER ), key, made );

}

bool content::serving_turn ( const stock::text& path, stock::list < uint8_t >& bytes, stock::text& why ) {

	const borrowed_program* by = borrowing_of ( path );
	taught_reader reader;

	if ( !by && !teaching_find ( path, reader ) )
		return true;

	served_root found;
	stock::list < uint8_t > made;
	noted_file note;
	int64_t started = os::clock_now ( );

	note.path = path;
	note.kind = by ? asset_kind::MODEL : reader.kind;
	note.from = bytes.count ( );

	cache_key key = cache_key_of ( bytes.data ( ), bytes.count ( ), note.kind, by ? stock::text ( by->words ) : teaching_words ( reader, path ) );

	serving_found ( stock::path_normalize ( path ), found );

	if ( !serving_kept ( found, key, made, note ) ) {

		if ( by )
			serving_borrow ( *by, path, found, key, made, note, why );
		else
			note.how = teaching_run ( path, bytes, made, why ) ? noted_how::MADE : noted_how::FAILED;

	}

	note.to = made.count ( );
	note.took = os::clock_now ( ) - started;

	if ( note.how == noted_how::FAILED )
		note.words = why;

	noting_add ( note );

	if ( note.how == noted_how::FAILED )
		return false;

	serving_keep ( found, key, made, note );
	bytes = stock::move ( made );

	return true;

}

os::file_error content::serving_load ( const stock::text& path, stock::list < uint8_t >& out, stock::text* why ) {

	os::file_error loaded = os::file_load ( path, out );
	asset_kind kind = kinds_of ( path );
	stock::list < settled_setting > settled;
	served_root found;
	stock::text said;

	if ( loaded == os::file_error::NONE && !serving_turn ( path, out, said ) ) {

		out.clear ( );

		if ( why )
			*why = said;

		return os::file_error::FAILED;

	}

	if ( loaded == os::file_error::NONE && kind == asset_kind::FONT )
		fonts::web_settle ( out );

	if ( loaded != os::file_error::NONE || !serving_cooks ( kind ) || ( kind == asset_kind::PICTURE && !pictures_fit ( out.data ( ), out.count ( ) ) ) )
		return loaded;

	stock::text whole = stock::path_normalize ( path );
	stock::text words;
	sound_cut cut;

	if ( !serving_found ( whole, found ) || !serving_words ( found.root, whole, kind, settled, cut, words ) )
		return loaded;

	cache_key key = cache_key_of ( out.data ( ), out.count ( ), kind, words );
	stock::list < uint8_t > made;
	noted_file note;
	int64_t started = os::clock_now ( );

	note.path = path;
	note.kind = kind;
	note.from = out.count ( );

	if ( !serving_kept ( found, key, made, note ) )
		note.how = serving_make ( out, kind, settled, cut, made, note.words ) ? noted_how::MADE : noted_how::FAILED;

	note.to = made.count ( );
	note.took = os::clock_now ( ) - started;
	noting_add ( note );

	if ( note.how == noted_how::FAILED )
		return loaded;

	serving_keep ( found, key, made, note );
	out = stock::move ( made );

	return loaded;

}