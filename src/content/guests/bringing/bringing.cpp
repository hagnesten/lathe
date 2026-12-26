#include "content/guests/bringing/bringing.h"
#include "content/guests/acting/acting.h"
#include "content/joining/joining.h"
#include "jobs/loops/loops.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void content::bringing_project ( const stock::text& folder, const stock::text& into, const import_site& site, stock::list < import_result >& out, import_progress* seen ) {

	guest_company company;
	stock::list < guest_step > steps;
	stock::text prefix;
	stock::text why;
	jobs::pool on;
	int32_t first = out.count ( );
	bool clash = false;

	if ( !census_take ( folder, company.census, why ) ) {

		import_result& made = out.emplace ( );

		made.from = folder;
		made.why = why;
		return;

	}

	stock::text to = stock::path_join ( into, company.census.name );

	if ( stock::path_within ( to, stock::path_normalize ( site.root ), prefix ) )
		prefix = stock::writer ( ).add ( prefix ).letter ( '/' ).take ( );
	else
		prefix = stock::text ( );

	if ( seen )
		seen->total.add ( company.census.files.count ( ) );

	bringing_plan ( company, to, prefix, steps );

	if ( seen )
		seen->total.add ( steps.count ( ) - company.census.files.count ( ) );

	on.start ( steps.count ( ) > IMPORTING_GRAIN ? 0 : 1 );

	jobs::parallel_for ( on, steps.count ( ), 1, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ )
			bringing_settle ( company, site, steps [ static_cast < int32_t > ( i ) ] );

	} );

	for ( const guest_step& one : steps ) {

		import_result& made = out.emplace ( );

		made.from = company.census.root;
		made.packed = true;
		made.to = one.to;
		made.kind = one.kind;
		made.why = one.why;

		if ( one.why.empty ( ) )
			parcels_judge ( site, made, one.state, one.joined );

		clash = clash || made.left == import_left::CLASH;

	}

	jobs::parallel_for ( on, steps.count ( ), 1, [ & ] ( const jobs::piece& part ) {

		for ( int64_t i = part.begin; i < part.end; i++ ) {

			import_result& one = out [ first + static_cast < int32_t > ( i ) ];

			if ( one.left == import_left::NONE && clash && one.why.empty ( ) )
				one.left = import_left::WAITING;
			else if ( one.left == import_left::NONE && one.why.empty ( ) )
				bringing_put ( company, site, steps [ static_cast < int32_t > ( i ) ], one );
			else if ( !clash && ( one.left == import_left::SAME || one.left == import_left::KEPT ) )
				bringing_remember ( company, site, steps [ static_cast < int32_t > ( i ) ] );

			if ( seen )
				seen->done.add ( 1 );

		}

	} );

	on.stop ( );

}

void content::bringing_plan ( guest_company& company, const stock::text& into, const stock::text& prefix, stock::list < guest_step >& out ) {

	guest_tally tally;
	stock::table < stock::text, stock::text > mixes;
	int32_t scenes = 0;

	for ( int32_t i = 0; i < company.census.files.count ( ); i++ ) {

		const guest_file& from = company.census.files [ i ];
		bool turned = from.kind == guest_kind::SCENE || from.kind == guest_kind::PREFAB;

		if ( from.kind == guest_kind::MATERIAL )
			bringing_coat ( company, i, into, prefix, mixes, tally, out );

		if ( !turned && from.kind != guest_kind::ASSET )
			continue;

		guest_step& made = out.emplace ( );

		made.file = i;
		made.kind = from.asset;
		made.to = stock::path_join ( into, from.relative );

		if ( !turned )
			continue;

		stock::lines_writer letters;
		guest_tally own;

		made.to = stock::writer ( ).add ( made.to.get ( ), made.to.size ( ) - stock::path_extension ( made.to ).size ( ) ).add ( "scene" ).take ( );

		if ( !turning_scene ( company, i, prefix, from.kind == guest_kind::SCENE ? tally : own, letters, made.why ) )
			continue;

		bringing_keep ( letters.out.get ( ), letters.out.size ( ), made.made );
		bringing_sides ( i, into, from.kind == guest_kind::SCENE ? tally : own, out );
		scenes++;

	}

	for ( const guest_mold& one : company.molds ) {

		guest_step& made = out.emplace ( );

		made.file = one.file;
		made.to = stock::path_join ( into, one.to );
		made.kind = asset_kind::MODEL;
		made.made = one.bytes;

	}

	stock::list < guest_play > plays;

	acting_plan ( company, prefix, tally, plays );

	for ( const guest_play& one : plays ) {

		guest_step& made = out.emplace ( );

		made.file = one.file;
		made.to = stock::path_join ( into, one.to );
		made.kind = kinds_of ( one.to );
		made.why = one.why;
		bringing_keep ( one.letters.get ( ), one.letters.size ( ), made.made );

	}

	guest_step& list = out.emplace ( );

	list.to = stock::path_join ( into, BRINGING_LIST );
	bringing_list ( company, tally, scenes, list.made );

}

void content::bringing_sides ( int32_t file, const stock::text& into, guest_tally& tally, stock::list < guest_step >& out ) {

	for ( const guest_side& one : tally.sides ) {

		guest_step& made = out.emplace ( );

		made.file = file;
		made.to = stock::path_join ( into, one.to );
		made.kind = kinds_of ( one.to );

		if ( one.bytes.empty ( ) )
			bringing_keep ( one.letters.get ( ), one.letters.size ( ), made.made );
		else
			made.made = one.bytes;

	}

	tally.sides.clear ( );

}

void content::bringing_coat ( guest_company& company, int32_t file, const stock::text& into, const stock::text& prefix, stock::table < stock::text, stock::text >& mixes, guest_tally& tally, stock::list < guest_step >& out ) {

	guest_coat coat;
	stock::text to = coating_place ( company.census.files [ file ].relative );
	bool fine = coating_read ( company, file, prefix, coat );
	guest_step& made = out.emplace ( );

	made.file = file;
	made.kind = asset_kind::MATERIAL;
	made.to = stock::path_join ( into, to );
	made.why = coat.why;

	if ( !fine )
		return;

	for ( const stock::text& one : coat.notes )
		turning_count ( tally.plainer, one );

	if ( coat.mix.wanted ( ) ) {

		stock::text named = stock::writer ( ).add ( coat.mix.metal ).letter ( '\n' ).add ( coat.mix.smooth ).letter ( '\n' ).add ( coat.mix.shade ).letter ( '\n' ).real ( coat.mix.scale ).take ( );
		stock::text place = stock::writer ( ).add ( to.get ( ), to.size ( ) - stock::length ( MATERIAL_ENDING ) ).add ( COATING_FINISH ).take ( );
		const stock::text* known = mixes.find ( named );
		const char* fields [ 2 ] = { "finish", "shade" };

		if ( known )
			place = *known;

		for ( int32_t i = 0; i < ( coat.mix.shade.empty ( ) ? 1 : 2 ); i++ ) {

			int32_t field = models::material_field_find ( fields [ i ] );

			models::material_path ( coat.made, models::material_fields [ field ] ) = stock::writer ( ).add ( prefix ).add ( place ).take ( );
			coat.made.set |= 1ull << field;

		}

		if ( !known ) {

			guest_step& mixed = out.emplace ( );

			mixed.file = file;
			mixed.kind = asset_kind::PICTURE;
			mixed.to = stock::path_join ( into, place );
			mixed.mix = coat.mix;
			mixes.set ( named, place );

		}

	}

	stock::text letters = models::material_text ( coat.made );

	bringing_keep ( letters.get ( ), letters.size ( ), out [ out.count ( ) - ( out.back ( ).mix.wanted ( ) ? 2 : 1 ) ].made );

}

void content::bringing_list ( const guest_company& company, const guest_tally& tally, int32_t scenes, stock::list < uint8_t >& out ) {

	stock::writer to;
	int32_t others = 0;
	int32_t scripts = 0;

	for ( const guest_file& one : company.census.files )
		others += one.kind == guest_kind::OTHER ? 1 : 0;

	for ( const guest_mold& one : company.molds )
		others -= company.census.files [ one.file ].kind == guest_kind::OTHER ? 1 : 0;

	to.add ( company.census.name ).add ( ", from Unity " ).add ( company.census.version.empty ( ) ? stock::text ( "of an unknown version" ) : company.census.version ).add ( "\n\n" );
	to.number ( scenes ).add ( scenes == 1 ? " scene or prefab, " : " scenes and prefabs, " ).number ( tally.entities ).add ( " entities in the scenes.\n" );

	if ( !tally.left.empty ( ) )
		to.add ( "\nLeft out of the scenes:\n" );

	for ( int32_t i = 0; i < tally.left.count ( ); i++ )
		to.add ( "  " ).number ( tally.left.values [ i ] ).add ( " x " ).add ( tally.left.keys [ i ] ).letter ( '\n' );

	if ( !tally.plainer.empty ( ) )
		to.add ( "\nLeft out of the materials:\n" );

	for ( int32_t i = 0; i < tally.plainer.count ( ); i++ )
		to.add ( "  " ).number ( tally.plainer.values [ i ] ).add ( " x " ).add ( tally.plainer.keys [ i ] ).letter ( '\n' );

	if ( others > 0 )
		to.letter ( '\n' ).number ( others ).add ( others == 1 ? " file of a kind Lathe does not read stayed behind.\n" : " files of kinds Lathe does not read stayed behind.\n" );

	for ( const guest_file& one : company.census.files )
		scripts += one.kind == guest_kind::SCRIPT ? 1 : 0;

	if ( scripts > 0 )
		to.add ( "\nScripts to write again:\n" );

	for ( const guest_script& one : tally.scripts ) {

		to.add ( "\n  " ).add ( company.census.files [ one.file ].relative ).add ( ", used " ).number ( one.uses ).add ( one.uses == 1 ? " time\n" : " times\n" );

		if ( !one.values.empty ( ) )
			to.add ( "    values: " );

		for ( int32_t i = 0; i < one.values.count ( ); i++ )
			to.add ( i == 0 ? "" : ", " ).add ( one.values [ i ] ).add ( i + 1 == one.values.count ( ) ? "\n" : "" );

		for ( const stock::text& place : one.places )
			to.add ( "    " ).add ( place ).letter ( '\n' );

		if ( one.places.count ( ) < one.uses )
			to.add ( "    and " ).number ( one.uses - one.places.count ( ) ).add ( " more\n" );

	}

	for ( int32_t i = 0; i < company.census.files.count ( ); i++ )
		if ( company.census.files [ i ].kind == guest_kind::SCRIPT && !tally.script_at.has ( i ) )
			to.add ( "\n  " ).add ( company.census.files [ i ].relative ).add ( ", in no scene\n" );

	bringing_keep ( to.get ( ), to.size ( ), out );

}

void content::bringing_settle ( const guest_company& company, const import_site& site, guest_step& one ) {

	stock::list < uint8_t > held;
	stock::list < uint8_t > wanted;

	if ( !one.why.empty ( ) || !os::file_exists ( one.to ) )
		return;

	if ( one.mix.wanted ( ) && !coating_mix ( one.mix, one.made, one.why ) )
		return;

	if ( one.made.empty ( ) && os::file_load ( company.census.files [ one.file ].path, wanted ) != os::file_error::NONE )
		return;

	const stock::list < uint8_t >& now = one.made.empty ( ) ? wanted : one.made;
	bool same = os::file_load ( one.to, held ) == os::file_error::NONE && held.count ( ) == now.count ( ) && stock::bytes_equal ( held.data ( ), now.data ( ), now.count ( ) );

	one.state = same ? parcel_state::SAME : held.empty ( ) ? parcel_state::DIFFERENT : joining_judge ( site, one.to, held, now, one.joined );

	if ( one.mix.wanted ( ) )
		one.made = stock::list < uint8_t > ( );

}

void content::bringing_put ( const guest_company& company, const import_site& site, const guest_step& one, import_result& out ) {

	stock::list < uint8_t > mixed;

	if ( one.mix.wanted ( ) && !coating_mix ( one.mix, mixed, out.why ) )
		return;

	const stock::list < uint8_t >& now = one.joined.joined ? one.joined.bytes : one.mix.wanted ( ) ? mixed : one.made;

	if ( ( one.state == parcel_state::DIFFERENT || one.state == parcel_state::JOINED ) && !parcels_set_aside ( site.root, one.to ) )
		out.why = stock::writer ( ).add ( "cannot keep a copy of " ).add ( one.to ).take ( );
	else if ( !os::folder_ready ( stock::path_parent ( one.to ) ) || ( now.empty ( ) ? os::file_copy ( company.census.files [ one.file ].path, one.to, true ) : os::file_replace ( one.to, now.data ( ), now.count ( ), false ) ) != os::file_error::NONE )
		out.why = stock::writer ( ).add ( "cannot write " ).add ( one.to ).take ( );
	else
		out.fine = true;

	if ( out.fine )
		bringing_remember ( company, site, one );

}

void content::bringing_remember ( const guest_company& company, const import_site& site, const guest_step& one ) {

	stock::list < uint8_t > bytes;
	stock::text why;

	if ( one.mix.wanted ( ) ? coating_mix ( one.mix, bytes, why ) : one.made.empty ( ) && os::file_load ( company.census.files [ one.file ].path, bytes ) == os::file_error::NONE )
		joining_keep ( site, one.to, bytes );
	else if ( !one.made.empty ( ) )
		joining_keep ( site, one.to, one.made );

}

void content::bringing_keep ( const char* letters, int32_t size, stock::list < uint8_t >& out ) {

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( letters ), size );

}