#include "content/links/links.h"
#include "image/atlas/atlas.h"
#include "content/teaching/teaching.h"
#include "content/database/database.h"
#include "content/settings/defaults/defaults.h"
#include "content/settings/ruling/ruling.h"
#include "content/sidecars/sidecars.h"
#include "image/decoding/decoding.h"
#include "jobs/loops/loops.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "sound/sources/sets/sets.h"
#include "sound/tones/tone/tone.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::links_scan ( asset_links& links, const stock::text& root ) {

	asset_links made;
	stock::list < stock::text > pending;
	stock::list < int32_t > unread;
	stock::list < os::folder_entry > found;
	jobs::pool on;

	made.root = stock::path_normalize ( root );

	if ( !os::file_is_folder ( made.root ) )
		return false;

	pending.push ( made.root );

	while ( !pending.empty ( ) && made.files.count ( ) < DATABASE_FILES_MOST ) {

		stock::text folder = stock::move ( pending.back ( ) );

		pending.pop ( );

		if ( os::folder_list ( folder, found ) != os::file_error::NONE )
			continue;

		os::folder_sort ( found );

		for ( const os::folder_entry& entry : found ) {

			stock::text path = stock::path_join ( folder, entry.name );
			link_file one;

			if ( entry.link || database_skip ( entry.name, entry.folder ) )
				continue;

			if ( entry.folder ) {

				pending.push ( path );

				continue;

			}

			one.role = links_role ( entry.name );

			if ( one.role == link_role::NONE )
				continue;

			one.path = stock::path_normalize ( path );
			one.kind = kinds_of ( entry.name );
			one.size = entry.size;
			one.modified = entry.modified;

			int32_t before = links_find ( links, one.path );

			if ( before >= 0 && links.files [ before ].size == one.size && links.files [ before ].modified == one.modified && links.files [ before ].kind == one.kind && links.files [ before ].role == one.role ) {

				one.binary = links.files [ before ].binary;
				one.mentions = stock::move ( links.files [ before ].mentions );

			} else if ( links_names ( one ) ) {

				unread.push ( made.files.count ( ) );

			}

			made.places.set ( links_key ( one.path ), made.files.count ( ) );
			made.files.push ( stock::move ( one ) );

		}

	}

	on.start ( unread.count ( ) > LINKS_GRAIN ? 0 : 1 );
	jobs::parallel_for ( on, unread.count ( ), LINKS_GRAIN, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ )
			links_read ( made.files [ unread [ static_cast < int32_t > ( i ) ] ] );

	} );
	on.stop ( );
	made.read = unread.count ( );
	links = stock::move ( made );
	links_join ( links );
	links_reach ( links );

	return true;

}

content::link_role content::links_own ( const stock::text& ending ) {

	const char* parts [ ] = { "mtl", "bin", "body", "motions", "flesh", "shade", "wires", "baked" };
	const char* data [ ] = { "scene", "lathe", "game", "pattern", "mind", "deeds", "page", "mixer", "turned", "score", "strings", "style", "actions", "steps", "lines", "json", "xml", "plist", "atlas", "tpsheet", "paper2dsprites" };
	const char* code [ ] = { "cpp", "h", "hpp", "c" };

	for ( const char* one : parts )
		if ( stock::equal_folded ( ending.get ( ), one ) )
			return link_role::PART;

	for ( const char* one : data )
		if ( stock::equal_folded ( ending.get ( ), one ) )
			return link_role::DATA;

	for ( const char* one : code )
		if ( stock::equal_folded ( ending.get ( ), one ) )
			return link_role::CODE;

	return ending.empty ( ) || ending.size ( ) >= LINKS_ENDING_MOST ? link_role::NONE : link_role::OTHER;

}

bool content::links_reserved ( const stock::text& ending ) {

	const char* more [ ] = { "asset", "parcel", "bank", "style" };

	for ( const char* one : more )
		if ( stock::equal_folded ( ending.get ( ), one ) )
			return true;

	return kinds_built ( ending ) != asset_kind::NONE || links_own ( ending ) != link_role::OTHER;

}

content::link_role content::links_role ( const stock::text& path ) {

	if ( sidecars_is ( path ) || ruling_is ( path ) )
		return link_role::NONE;

	return kinds_of ( path ) != asset_kind::NONE ? link_role::ASSET : links_own ( stock::path_extension ( path ) );

}

bool content::links_names ( const link_file& one ) {

	if ( one.role == link_role::ASSET )
		return one.kind == asset_kind::MODEL || one.kind == asset_kind::MAP || one.kind == asset_kind::TABLE || one.kind == asset_kind::DATA || one.kind == asset_kind::MACHINE || one.kind == asset_kind::MATERIAL || one.kind == asset_kind::CELS || one.kind == asset_kind::TILES ||sound::sets_known ( one.path ) || sound::tone_known ( one.path );

	return one.role != link_role::NONE && one.role != link_role::OTHER && !stock::equal_folded ( stock::path_extension ( one.path ).get ( ), "bin" ) && !stock::equal_folded ( stock::path_extension ( one.path ).get ( ), "baked" );

}

bool content::links_ending ( const stock::text& ending ) {

	const char* more [ ] = { "mtl", "bin", "scene", "pattern", "mind", "deeds", "page", "mixer", "turned", "score", "strings", "shade", "wires", "baked", "json", "xml", "plist", "atlas", "tpsheet", "paper2dsprites" };

	if ( kinds_built ( ending ) != asset_kind::NONE || teaching_kind ( ending ) != asset_kind::NONE )
		return true;

	for ( const char* one : more )
		if ( stock::equal_folded ( ending.get ( ), one ) )
			return true;

	return false;

}

bool content::links_written ( const link_file& from, const stock::text& words ) {

	const char* data [ ] = { "csv", "tsv", "json", "xml" };
	stock::text ending = stock::path_extension ( words );

	if ( !links_ending ( ending ) )
		return true;

	for ( const char* one : data )
		if ( from.role == link_role::CODE && stock::equal_folded ( ending.get ( ), one ) )
			return true;

	return false;

}

stock::text content::links_key ( const stock::text& path ) {

	stock::writer out;

	for ( int32_t i = 0; i < path.size ( ); i++ )
		out.letter ( stock::lower ( path [ i ] ) );

	return out.take ( );

}

void content::links_read ( link_file& one ) {

	stock::list < uint8_t > bytes;

	if ( one.size > LINKS_FILE_MOST || os::file_load ( one.path, bytes ) != os::file_error::NONE )
		return;

	for ( int32_t i = 0; i < bytes.count ( ) && i < 4096 && !one.binary; i++ )
		one.binary = bytes [ i ] == 0;

	bool quotes = one.role == link_role::CODE || one.path.ends ( ".scene" ) || one.path.ends ( ".pattern" );

	links_mentions ( bytes.data ( ), bytes.count ( ), quotes, one.mentions );

	links_frames ( one, bytes );

	if ( one.role == link_role::CODE )
		links_cues ( bytes.data ( ), bytes.count ( ), one.mentions );

}

void content::links_frames ( link_file& one, const stock::list < uint8_t >& bytes ) {

	image::atlas sheet;
	stock::group < stock::text > names;
	stock::list < link_mention > kept;
	stock::text why;

	if ( one.mentions.empty ( ) || !image::atlas_ending ( one.path ) || !image::atlas_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), sheet, why ) )
		return;

	for ( const image::atlas_frame& frame : sheet.frames )
		names.add ( frame.name );

	for ( link_mention& mention : one.mentions )
		if ( !names.has ( mention.words ) || mention.words == sheet.image || sheet.pages.find ( mention.words ) >= 0 )
			kept.push ( stock::move ( mention ) );

	one.mentions = stock::move ( kept );

}

bool content::links_span ( const uint8_t* bytes, int64_t size, int64_t& at, int64_t& from, int64_t& end ) {

	for ( ; at < size; at++ ) {

		if ( bytes [ at ] != '.' )
			continue;

		end = at + 1;
		from = at;

		while ( end < size && end - at <= LINKS_ENDING_MOST && links_plain ( bytes [ end ] ) )
			end++;

		bool longer = ( end < size && bytes [ end ] == '_' ) || ( end + 1 < size && bytes [ end ] == '.' && links_plain ( bytes [ end + 1 ] ) );

		if ( end - at < 2 || end - at > LINKS_ENDING_MOST || longer )
			continue;

		bool known = links_ending ( stock::text ( reinterpret_cast < const char* > ( bytes + at + 1 ), static_cast < int32_t > ( end - at - 1 ) ) );

		if ( !known && ( end >= size || bytes [ end ] != '"' ) )
			continue;

		while ( from > 0 && at - from < LINKS_WORDS_MOST && links_letter ( bytes [ from - 1 ] ) )
			from--;

		if ( !known && ( from == 0 || bytes [ from - 1 ] != '"' ) )
			continue;

		at++;

		return true;

	}

	return false;

}

void content::links_mentions ( const uint8_t* bytes, int64_t size, bool code, stock::list < link_mention >& out ) {

	stock::group < stock::text > seen;
	int64_t from = 0;
	int64_t end = 0;

	for ( int64_t at = 1; links_span ( bytes, size, at, from, end ); ) {

		link_mention made;

		made.quoted = from > 0 && bytes [ from - 1 ] == '"';
		made.words = stock::text ( reinterpret_cast < const char* > ( bytes + from ), static_cast < int32_t > ( end - from ) );

		int32_t mark = made.words.find ( "#" );

		if ( made.words.find ( "://" ) > 0 || ( made.quoted && mark > 0 && kinds_of ( made.words.part ( 0, mark ) ) == asset_kind::PICTURE ) )
			continue;

		link_mention side;

		side.quoted = made.quoted;
		side.words = made.quoted ? links_side ( bytes + end, size - end, made.words ) : stock::text ( );

		if ( from < at - 1 && ( made.quoted || !code ) && seen.add ( made.words ) )
			out.push ( stock::move ( made ) );

		if ( !side.words.empty ( ) && seen.add ( side.words ) )
			out.push ( stock::move ( side ) );

	}

}

stock::text content::links_side ( const uint8_t* bytes, int64_t size, const stock::text& picture ) {

	int64_t end = 1;

	if ( size < 1 || bytes [ 0 ] != DECODING_MARK )
		return stock::text ( );

	while ( end < size && end < LINKS_WORDS_MOST && links_letter ( bytes [ end ] ) )
		end++;

	return image::decoding_side ( picture, stock::text ( reinterpret_cast < const char* > ( bytes + 1 ), static_cast < int32_t > ( end - 1 ) ) );

}

void content::links_cues ( const uint8_t* bytes, int64_t size, stock::list < link_mention >& out ) {

	stock::group < stock::text > seen;
	int64_t from = -1;

	for ( int64_t i = 0; i < size; i++ ) {

		if ( bytes [ i ] == '\n' ) {

			from = -1;

			continue;

		}

		if ( bytes [ i ] != '"' || ( i > 0 && bytes [ i - 1 ] == '\\' ) )
			continue;

		if ( from < 0 ) {

			from = i + 1;

			continue;

		}

		link_mention made;

		made.cue = true;
		made.words = i - from <= LINKS_CUE_MOST ? stock::text ( reinterpret_cast < const char* > ( bytes + from ), static_cast < int32_t > ( i - from ) ) : stock::text ( );
		from = -1;

		if ( !made.words.empty ( ) && made.words.find ( "." ) < 0 && seen.add ( made.words ) )
			out.push ( stock::move ( made ) );

	}

}

bool content::links_plain ( uint8_t letter ) {

	return ( letter >= '0' && letter <= '9' ) || ( ( letter | 0x20 ) >= 'a' && ( letter | 0x20 ) <= 'z' );

}

bool content::links_letter ( uint8_t letter ) {

	return letter >= 0x20 && letter != 0x7f && letter != '"' && letter != '<' && letter != '>' && letter != '|' && letter != '*' && letter != '?' && letter != '`';

}

bool content::links_cut ( char letter ) {

	return letter == ' ' || letter == '=' || letter == '(' || letter == ',' || letter == ';' || letter == ':' || letter == '\'' || letter == '[' || letter == '{';

}

stock::text content::links_unescape ( const stock::text& words ) {

	stock::writer out;

	for ( int32_t i = 0; i < words.size ( ); i++ ) {

		int32_t value = 0;
		int32_t digits = 0;

		for ( ; words [ i ] == '%' && digits < 2 && i + 1 + digits < words.size ( ); digits++ ) {

			char letter = stock::lower ( words [ i + 1 + digits ] );

			if ( letter >= '0' && letter <= '9' )
				value = value * 16 + letter - '0';
			else if ( letter >= 'a' && letter <= 'f' )
				value = value * 16 + letter - 'a' + 10;
			else
				break;

		}

		if ( digits == 2 && value >= 0x20 ) {

			out.letter ( static_cast < char > ( value ) );
			i += 2;

		} else {

			out.letter ( words [ i ] );

		}

	}

	return out.take ( );

}

int32_t content::links_find ( const asset_links& links, const stock::text& path ) {

	const int32_t* at = links.places.find ( links_key ( path ) );

	return at ? *at : -1;

}

void content::links_resting ( const asset_links& links, const stock::text& path, stock::list < stock::text >& out ) {

	stock::list < int32_t > near;
	int32_t first = links_find ( links, path );

	out.clear ( );

	if ( first >= 0 )
		near.push ( first );

	for ( int32_t i = 0; i < near.count ( ); i++ ) {

		for ( int32_t user : links.files [ near [ i ] ].users ) {

			const link_file& one = links.files [ user ];
			bool model = one.kind == asset_kind::MODEL;

			if ( ( !model && !stock::equal_folded ( stock::path_extension ( one.path ).get ( ), "mtl" ) ) || near.has ( user ) )
				continue;

			near.push ( user );

			if ( model )
				out.push ( one.path );

		}

	}

}

int32_t content::links_resolve ( const asset_links& links, const link_file& from, const link_mention& mention ) {

	stock::text folder = stock::path_parent ( from.path );

	if ( mention.cue )
		return links_find ( links, stock::writer ( ).add ( links.root ).add ( "/" LINKS_CUES "/" ).add ( mention.words ).add ( ".wav" ).take ( ) );

	stock::text spelled [ 2 ] = { mention.words, links_unescape ( mention.words ) };
	int32_t start = 0;
	bool beside = false;

	for ( const stock::text& words : spelled ) {

		int32_t at = links_resolve_words ( links, from, words, start, beside );

		if ( at >= 0 )
			return at;

	}

	return from.kind == asset_kind::MODEL ? links_find ( links, stock::path_join ( folder, stock::path_name ( stock::path_normalize ( mention.words ) ) ) ) : -1;

}

void content::links_use ( asset_links& links, int32_t user, int32_t used ) {

	if ( used < 0 || used == user || links.files [ user ].uses.find ( used ) >= 0 )
		return;

	links.files [ user ].uses.push ( used );
	links.files [ used ].users.push ( user );

}

void content::links_use_folder ( asset_links& links, int32_t user, const stock::text& words ) {

	if ( words.size ( ) < 2 || !words.ends ( "/" ) || words.starts ( "/" ) || words.find ( ".." ) >= 0 || words.find ( ":" ) >= 0 )
		return;

	stock::text folder = links_key ( stock::writer ( ).add ( links.root ).letter ( '/' ).add ( words ).take ( ) );

	for ( int32_t i = 0; i < links.files.count ( ); i++ ) {

		stock::text path = links_key ( links.files [ i ].path );

		if ( path.starts ( folder.get ( ) ) && path.ends ( ".json" ) )
			links_use ( links, user, i );

	}

}

bool content::links_rooted ( const link_file& one ) {

	stock::text ending = stock::path_extension ( one.path );

	return one.kind == asset_kind::MATERIAL || stock::equal_folded ( ending.get ( ), "shade" ) || stock::equal_folded ( ending.get ( ), "wires" );

}

int32_t content::links_resolve_words ( const asset_links& links, const link_file& from, const stock::text& words, int32_t& start, bool& beside ) {

	bool rooted = links_rooted ( from );
	stock::text folder = rooted ? links.root : stock::path_parent ( from.path );

	for ( start = 0; start < words.size ( ); start++ ) {

		if ( words [ start ] == ' ' || ( start > 0 && !links_cut ( words [ start - 1 ] ) ) )
			continue;

		stock::text named = stock::path_normalize ( words.part ( start, words.size ( ) - start ) );
		bool whole = stock::path_is_absolute ( named );
		int32_t at = links_find ( links, whole ? named : stock::path_normalize ( stock::path_join ( folder, named ) ) );

		beside = at >= 0 && !whole && !rooted;

		if ( at < 0 && !whole )
			at = links_find ( links, stock::path_normalize ( stock::path_join ( links.root, named ) ) );

		if ( at >= 0 )
			return at;

	}

	return -1;

}

void content::links_join ( asset_links& links ) {

	const char* beside [ ] = { ".body", ".motions", ".flesh" };

	for ( int32_t i = 0; i < links.files.count ( ); i++ ) {

		link_file& one = links.files [ i ];

		for ( const char* ending : beside )
			if ( one.kind == asset_kind::MODEL )
				links_use ( links, i, links_find ( links, stock::path_join ( stock::path_parent ( one.path ), stock::writer ( ).add ( stock::path_stem ( one.path ) ).add ( ending ).take ( ) ) ) );

		for ( const link_mention& mention : one.mentions ) {

			int32_t used = links_resolve ( links, one, mention );

			if ( mention.cue )
				links_use_folder ( links, i, mention.words );

			if ( used >= 0 ) {

				links_use ( links, i, used );

			} else if ( !mention.cue && !one.binary && mention.words.find ( "://" ) < 0 && !links_written ( one, mention.words ) ) {

				int32_t start = 0;

				for ( int32_t at = 0; !mention.quoted && at < mention.words.size ( ); at++ )
					if ( links_cut ( mention.words [ at ] ) )
						start = at + 1;

				one.missing.push ( mention.words.part ( start, mention.words.size ( ) - start ) );

			}

		}

	}

}

void content::links_reach ( asset_links& links ) {

	stock::list < int32_t > waiting;

	for ( int32_t i = 0; i < links.files.count ( ); i++ ) {

		link_file& one = links.files [ i ];

		one.reached = one.role == link_role::DATA || one.role == link_role::CODE;

		if ( one.reached )
			waiting.push ( i );

	}

	for ( int32_t next = 0; next < waiting.count ( ); next++ )
		for ( int32_t used : links.files [ waiting [ next ] ].uses ) {

			if ( links.files [ used ].reached )
				continue;

			links.files [ used ].reached = true;
			waiting.push ( used );

		}

}

bool content::links_unused ( const link_file& one ) {

	return !one.reached && one.role == link_role::ASSET;

}