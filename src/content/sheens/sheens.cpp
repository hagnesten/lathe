#include "content/sheens/sheens.h"
#include "content/joining/joining.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::sheens_is ( const stock::text& path ) {

	return models::mtlx_is ( path ) && !os::file_is_folder ( path ) && os::file_exists ( path );

}

bool content::sheens_file ( void*, const stock::text& path, stock::list < char >& out ) {

	stock::list < uint8_t > read;
	int64_t size = 0;

	if ( !models::mtlx_is ( path ) || os::file_size ( path, size ) != os::file_error::NONE || size > MTLX_BYTES_MOST || os::file_load ( path, read ) != os::file_error::NONE )
		return false;

	out.clear ( );
	out.add ( reinterpret_cast < const char* > ( read.data ( ) ), read.count ( ) );

	return true;

}

void content::sheens_letters ( const stock::text& words, stock::list < uint8_t >& out ) {

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( words.get ( ) ), words.size ( ) );

}

stock::text content::sheens_name ( const stock::text& wanted, const char* ending, stock::group < stock::text >& taken ) {

	stock::writer plain;

	for ( int32_t i = 0; i < wanted.size ( ) && i < SHEENS_NAME_MOST; i++ ) {

		char letter = wanted [ i ];
		bool fits = ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' ) || ( letter >= '0' && letter <= '9' ) || letter == '-' || letter == ' ' || static_cast < uint8_t > ( letter ) >= 0x80;

		plain.letter ( fits ? letter : '_' );

	}

	stock::text stem = plain.take ( );

	if ( !parcels_fits ( stock::writer ( ).add ( stem ).add ( ending ).take ( ) ) )
		stem = stock::text ( "material" );

	for ( int32_t number = 1; ; number++ ) {

		stock::writer made;

		made.add ( stem );

		if ( number > 1 )
			made.letter ( '_' ).number ( number );

		stock::text name = made.add ( ending ).take ( );
		stock::text folded = importing_folded ( name );

		if ( taken.has ( folded ) )
			continue;

		taken.add ( folded );

		return name;

	}

}

const stock::text* content::sheens_picture ( const stock::text& from, const stock::text& into, const import_site& site, const stock::list < import_result >& brought, stock::group < stock::text >& taken, stock::list < sheen_picture >& known, stock::list < sheen_step >& out, stock::writer& notes ) {

	for ( const sheen_picture& one : known )
		if ( one.from == from )
			return one.to.empty ( ) ? nullptr : &one.to;

	stock::text source = from;
	int32_t tile = from.find ( "<UDIM>" );
	stock::text to;
	bool there = false;

	if ( tile >= 0 ) {

		source = stock::writer ( ).add ( from.part ( 0, tile ) ).add ( "1001" ).add ( from.part ( tile + 6, from.size ( ) - tile - 6 ) ).take ( );
		notes.add ( stock::path_name ( from ) ).add ( ": only the first tile, 1001, is used\n" );

	}

	sheen_picture& made = known.emplace ( );

	made.from = from;

	for ( const import_result& one : brought )
		if ( one.from == source && one.fine && !one.folder ) {

			to = one.to;
			there = true;

		}

	if ( !there && ( kinds_of ( source ) != asset_kind::PICTURE || os::file_is_folder ( source ) || !os::file_exists ( source ) ) ) {

		notes.add ( stock::path_name ( source ) ).add ( kinds_of ( source ) == asset_kind::PICTURE ? ": there is no such picture beside the document\n" : ": is not a picture that can be read\n" );

		return nullptr;

	}

	if ( !there ) {

		stock::text ending = stock::writer ( ).letter ( '.' ).add ( stock::path_extension ( source ) ).take ( );

		to = stock::path_join ( stock::path_join ( into, "pictures" ), sheens_name ( stock::path_stem ( source ), ending.get ( ), taken ) );

		sheen_step& step = out.emplace ( );

		step.from = source;
		step.to = to;
		step.kind = asset_kind::PICTURE;

	}

	if ( !stock::path_within ( to, stock::path_normalize ( site.root ), made.to ) )
		made.to = to;

	return &made.to;

}

bool content::sheens_plan ( const stock::text& path, const stock::text& into, const import_site& site, const stock::list < import_result >& brought, stock::list < sheen_step >& out, stock::text& why ) {

	models::mtlx_document read;
	stock::list < models::mtlx_look > looks;
	stock::group < stock::text > names;
	stock::group < stock::text > pictures;
	stock::list < sheen_picture > known;
	stock::writer notes;
	int32_t fine = 0;

	if ( !models::mtlx_read ( path, sheens_file, nullptr, read, why ) )
		return false;

	models::mtlx_looks ( read, looks );

	for ( const stock::text& one : read.missing )
		if ( one.find ( "libraries/" ) < 0 )
			notes.add ( stock::path_name ( one ) ).add ( ": the document includes this file, which is not there\n" );

	for ( models::mtlx_look& look : looks ) {

		if ( !look.why.empty ( ) ) {

			notes.add ( look.name ).add ( ": left out, " ).add ( look.why ).letter ( '\n' );

			if ( why.empty ( ) )
				why = stock::writer ( ).add ( look.name ).add ( ": " ).add ( look.why ).take ( );

			continue;

		}

		for ( const stock::text& one : look.notes )
			notes.add ( look.name ).add ( ": " ).add ( one ).letter ( '\n' );

		for ( const stock::text& picture : look.pictures ) {

			const stock::text* placed = sheens_picture ( picture, into, site, brought, pictures, known, out, notes );

			for ( stock::text& one : look.made.pictures )
				if ( one == picture )
					one = placed ? *placed : stock::text ( );

			for ( models::wire_node& node : look.graph.nodes ) {

				for ( int32_t i = node.parts.count ( ) - 1; i >= 0; i-- ) {

					models::wire_part& part = node.parts [ i ];

					if ( part.value != models::wire_value::WORDS || !( part.words == picture ) )
						continue;

					if ( placed )
						part.words = *placed;
					else
						node.parts.remove ( i );

				}

			}

		}

		for ( int32_t i = 0; i < MATERIAL_FIELDS; i++ )
			if ( models::material_fields [ i ].kind == models::material_kind::PICTURE && models::material_path ( look.made, models::material_fields [ i ] ).empty ( ) )
				look.made.set &= ~( 1ull << i );

		if ( !look.graph.nodes.empty ( ) ) {

			sheen_step& graph = out.emplace ( );

			graph.to = stock::path_join ( into, sheens_name ( look.name, WIRES_ENDING, names ) );
			graph.kind = kinds_of ( graph.to );
			sheens_letters ( models::wires_text ( look.graph ), graph.made );

			if ( !stock::path_within ( graph.to, stock::path_normalize ( site.root ), look.made.code ) )
				look.made.code = graph.to;

		}

		sheen_step& made = out.emplace ( );

		made.to = stock::path_join ( into, sheens_name ( look.name, MATERIAL_ENDING, names ) );
		made.kind = asset_kind::MATERIAL;
		sheens_letters ( models::material_text ( look.made ), made.made );
		fine++;

	}

	if ( fine == 0 ) {

		if ( why.empty ( ) )
			why = stock::text ( "it holds no materials" );

		return false;

	}

	why = stock::text ( );

	if ( notes.size ( ) > 0 ) {

		sheen_step& made = out.emplace ( );

		made.to = stock::path_join ( into, SHEENS_NOTES );
		made.kind = kinds_of ( made.to );
		sheens_letters ( notes.take ( ), made.made );

	}

	return true;

}

void content::sheens_settle ( const import_site& site, sheen_step& one ) {

	stock::list < uint8_t > held;
	stock::list < uint8_t > wanted;

	if ( !os::file_exists ( one.to ) )
		return;

	if ( !one.from.empty ( ) && os::file_load ( one.from, wanted ) != os::file_error::NONE )
		return;

	const stock::list < uint8_t >& now = one.from.empty ( ) ? one.made : wanted;
	bool same = os::file_load ( one.to, held ) == os::file_error::NONE && held.count ( ) == now.count ( ) && stock::bytes_equal ( held.data ( ), now.data ( ), now.count ( ) );

	one.state = same ? parcel_state::SAME : held.empty ( ) ? parcel_state::DIFFERENT : joining_judge ( site, one.to, held, now, one.joined );

}

void content::sheens_put ( const import_site& site, const sheen_step& one, import_result& out ) {

	const stock::list < uint8_t >& now = one.joined.joined ? one.joined.bytes : one.made;

	if ( ( one.state == parcel_state::DIFFERENT || one.state == parcel_state::JOINED ) && !parcels_set_aside ( site.root, one.to ) )
		out.why = stock::writer ( ).add ( "cannot keep a copy of " ).add ( one.to ).take ( );
	else if ( !os::folder_ready ( stock::path_parent ( one.to ) ) || ( one.from.empty ( ) || one.joined.joined ? os::file_replace ( one.to, now.data ( ), now.count ( ), false ) : os::file_copy ( one.from, one.to, true ) ) != os::file_error::NONE )
		out.why = stock::writer ( ).add ( "cannot write " ).add ( one.to ).take ( );
	else
		out.fine = true;

	if ( out.fine )
		sheens_remember ( site, one );

}

void content::sheens_remember ( const import_site& site, const sheen_step& one ) {

	stock::list < uint8_t > bytes;

	if ( one.from.empty ( ) )
		joining_keep ( site, one.to, one.made );
	else if ( os::file_load ( one.from, bytes ) == os::file_error::NONE )
		joining_keep ( site, one.to, bytes );

}

void content::sheens_bring ( const stock::text& path, const stock::text& into, const import_site& site, stock::list < import_result >& out, import_progress* seen ) {

	stock::list < sheen_step > steps;
	stock::text folder = stock::path_join ( into, stock::path_stem ( path ) );
	stock::text why;
	int32_t first = out.count ( );
	bool clash = false;

	if ( !sheens_plan ( path, folder, site, out, steps, why ) ) {

		import_result& made = out.emplace ( );

		made.from = path;
		made.why = stock::writer ( ).add ( stock::path_name ( path ) ).add ( ": " ).add ( why ).take ( );

		return;

	}

	if ( seen )
		seen->total.add ( steps.count ( ) );

	for ( sheen_step& one : steps ) {

		import_result& made = out.emplace ( );

		sheens_settle ( site, one );
		made.from = path;
		made.packed = true;
		made.to = one.to;
		made.kind = one.kind;
		parcels_judge ( site, made, one.state, one.joined );
		clash = clash || made.left == import_left::CLASH;

	}

	for ( int32_t i = 0; i < steps.count ( ); i++ ) {

		import_result& one = out [ first + i ];

		if ( one.left == import_left::NONE && clash )
			one.left = import_left::WAITING;
		else if ( one.left == import_left::NONE )
			sheens_put ( site, steps [ i ], one );
		else if ( !clash && ( one.left == import_left::SAME || one.left == import_left::KEPT ) )
			sheens_remember ( site, steps [ i ] );

		if ( seen )
			seen->done.add ( 1 );

	}

}