#include "workshop/auditing/auditing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/calling/calling.h"
#include "workshop/journal/journal.h"
#include "workshop/linking/linking.h"
#include "workshop/machining/machining.h"
#include "workshop/naming/naming.h"
#include "workshop/project/project.h"
#include "workshop/querying/querying.h"
#include "workshop/revising/revising.h"
#include "workshop/staying/staying.h"
#include "code/build/driver/driver.h"
#include "content/depot/speaking/speaking.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "sdk/lathe/lathe.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/scenes/scenes.h"

void workshop::auditing_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "checkup",
			.title = "Check the project",
			.shape = gui::glyph::SCAN,
			.description = "Looks through the open scene, the game's files and its code for slow settings, risky code and names the SDK does not have, as after an engine update. Lists what it found, one per line: scene, files or code, what is wrong, where, and after the last tab the action that fixes it when there is one.",
			.menu = "Game/Check the project",
			.keywords = "audit auditor lint analyze performance upgrade migrate deprecated obsolete slow problems doctor",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = auditing_run
		},
		{
			.name = "code_swap",
			.title = "Swap a name in code",
			.description = "Puts another name in place of one on a line of the game's code, every time it stands there as a whole word. It is one step to undo.",
			.keywords = "rename replace identifier call upgrade",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = auditing_swap,
			.arguments = {
				{ .name = "file", .tip = "The code file, named from the game's folder", .required = true },
				{ .name = "line", .kind = argument_kind::WHOLE, .tip = "The line it is on, from 1", .required = true, .least = 1.0 },
				{ .name = "from", .tip = "The name that is there", .required = true },
				{ .name = "to", .tip = "The name to put there", .required = true }
			}
		}
	};

	actions_rows ( registry, rows );

}

const char* workshop::auditing_kind_name ( audit_kind kind ) {

	return kind == audit_kind::SCENE ? "scene" : kind == audit_kind::FILES ? "files" : "code";

}

void workshop::auditing_scene ( const world::world& in, stock::list < audit_finding >& out ) {

	stock::list < audit_lamp > lamps;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );

		if ( !one.valid ( ) || !world::scene_key ( in, one ) )
			continue;

		uint64_t id = world::scene_key ( in, one );
		stock::text title = naming_title ( in, one );
		auto note = [ & ] ( const char* what, stock::text words, stock::text fix ) {

			audit_finding made;

			made.title = what;
			made.place = title;
			made.words = stock::move ( words );
			made.fix = stock::move ( fix );
			made.id = id;
			out.push ( stock::move ( made ) );

		};
		lathe::rigid_body_3d body;
		lathe::collider_3d solid;
		lathe::light_3d lamp;
		lathe::particles_3d dust;

		if ( in.types.still >= 0 && world::world_has ( in, one, in.types.still ) ) {

			stock::text wrong = staying_wrong ( in, one );

			if ( !wrong.empty ( ) )
				note ( "Marked still, but something moves it", wrong, action_line ( "still_mark" ).entity ( "id", id ).text ( "still", "off" ).text ( "below", "off" ).take ( ) );

		}

		if ( world::cells_read ( in, one, in.types.rigid_body_3d, body ) && body.kind == lathe::BODY_DYNAMIC && world::cells_read ( in, one, in.types.collider_3d, solid ) && solid.shape == lathe::COLLIDER_MODEL )
			note ( "Falling body with a whole model as its collider", stock::text ( "collider_3d.shape = model" ), action_line ( "field_set" ).entity ( "id", id ).text ( "field", "collider_3d.shape" ).text ( "values", "wrap" ).take ( ) );

		if ( world::cells_read ( in, one, in.types.particles_3d, dust ) && dust.most > AUDITING_PARTICLES_MOST )
			note ( "Very many particles", stock::writer ( ).add ( "particles_3d.most = " ).natural ( dust.most ).take ( ), action_line ( "field_set" ).entity ( "id", id ).text ( "field", "particles_3d.most" ).text ( "values", stock::writer ( ).natural ( AUDITING_PARTICLES_MOST ).take ( ) ).take ( ) );

		if ( !world::cells_read ( in, one, in.types.light_3d, lamp ) || !lamp.shadows )
			continue;

		if ( lamp.kind != lathe::LIGHT_3D_SUN )
			lamps.push ( { id, lamp.range } );
		else if ( lamp.ring_size > AUDITING_RING_MOST )
			note ( "Very large shadow pictures", stock::writer ( ).add ( "light_3d.ring_size = " ).natural ( lamp.ring_size ).take ( ), action_line ( "field_set" ).entity ( "id", id ).text ( "field", "light_3d.ring_size" ).text ( "values", stock::writer ( ).number ( AUDITING_RING_FINE ).take ( ) ).take ( ) );

	}

	stock::sort_stable ( lamps, [ ] ( const audit_lamp& a, const audit_lamp& b ) { return a.range > b.range; } );

	for ( int32_t i = AUDITING_SHADOWS_MOST; i < lamps.count ( ); i++ ) {

		audit_finding made;

		made.title = "One of many lights with shadows";
		made.place = naming_title ( in, world::scenes_find ( in, lamps [ i ].id ) );
		made.words = stock::writer ( ).add ( "light_3d.range = " ).real ( lamps [ i ].range ).take ( );
		made.fix = action_line ( "field_set" ).entity ( "id", lamps [ i ].id ).text ( "field", "light_3d.shadows" ).text ( "values", "false" ).take ( );
		made.id = lamps [ i ].id;
		out.push ( stock::move ( made ) );

	}

	auditing_twins ( in, out );

}

void workshop::auditing_twins ( const world::world& in, stock::list < audit_finding >& out ) {

	stock::table < stock::text, uint64_t > seen;

	for ( int32_t index = 0; index < in.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( in.entities, static_cast < uint32_t > ( index ) );
		const world::entity* below = nullptr;
		lathe::model_3d model;

		if ( !one.valid ( ) || !world::scene_key ( in, one ) || !world::cells_read ( in, one, in.types.model_3d, model ) || world::hierarchy_children ( in, one, below ) > 0 )
			continue;

		stock::text path ( world::cells_text ( in, model.path ) );

		if ( path.empty ( ) )
			continue;

		world::placed_transform placed = play::drawing_place ( in, one );
		stock::writer key;
		const double parts [ 10 ] = { placed.position.x, placed.position.y, placed.position.z, placed.rotation.x, placed.rotation.y, placed.rotation.z, placed.rotation.w, placed.scale.x, placed.scale.y, placed.scale.z };

		key.add ( path );

		for ( double part : parts )
			key.letter ( ' ' ).fixed ( part, 4 );

		stock::text whole = key.take ( );
		const uint64_t* first = seen.find ( whole );

		if ( !first ) {

			seen.set ( whole, world::scene_key ( in, one ) );

			continue;

		}

		audit_finding made;

		made.title = "The same model twice in one place";
		made.place = naming_title ( in, one );
		made.words = path;
		made.id = world::scene_key ( in, one );
		made.fix = action_line ( "entity_destroy" ).entity ( "id", made.id ).take ( );
		out.push ( stock::move ( made ) );

	}

}

int32_t workshop::auditing_png_side ( const stock::text& path ) {

	os::file from;
	uint8_t head [ 24 ] = { };
	int64_t got = 0;

	if ( from.open ( path, os::file_mode::READ, os::file_share::ALL ) != os::file_error::NONE || from.read_at ( 0, head, sizeof ( head ), got ) != os::file_error::NONE || got != sizeof ( head ) || head [ 0 ] != 0x89 || head [ 1 ] != 'P' || head [ 2 ] != 'N' || head [ 3 ] != 'G' )
		return 0;

	int32_t wide = ( head [ 17 ] << 16 ) | ( head [ 18 ] << 8 ) | head [ 19 ];
	int32_t high = ( head [ 21 ] << 16 ) | ( head [ 22 ] << 8 ) | head [ 23 ];

	return stock::max ( wide, high );

}

bool workshop::auditing_files ( action_context& at, stock::list < audit_finding >& out, stock::text& why ) {

	content::asset_links own;
	content::asset_links* links = nullptr;

	if ( !linking_read ( at, own, links, why ) )
		return false;

	for ( const content::link_file& one : links->files ) {

		stock::text path = querying_relative ( links->root, one.path );

		for ( const stock::text& name : one.missing ) {

			audit_finding made;

			made.kind = audit_kind::FILES;
			made.title = "A file it names is missing";
			made.place = path;
			made.words = name;
			out.push ( stock::move ( made ) );

		}

		int32_t side = one.kind == content::asset_kind::PICTURE && path.ends ( ".png" ) ? auditing_png_side ( one.path ) : 0;
		stock::text notes;

		if ( side <= AUDITING_PICTURE_MOST || ( revising_load ( stock::writer ( ).add ( one.path ).add ( ".asset" ).take ( ), notes ) && notes.find ( "largest" ) >= 0 ) )
			continue;

		audit_finding made;

		made.kind = audit_kind::FILES;
		made.title = "Very large picture";
		made.place = path;
		made.words = stock::writer ( ).number ( side ).add ( " px" ).take ( );
		made.fix = action_line ( "import_set" ).text ( "files", path ).text ( "name", "largest" ).text ( "value", stock::writer ( ).number ( AUDITING_PICTURE_MOST ).take ( ) ).take ( );
		out.push ( stock::move ( made ) );

	}

	return true;

}

void workshop::auditing_tokens ( const stock::text& letters, stock::list < code::token >& out ) {

	code::lexer state;
	code::token one;

	out.clear ( );
	code::lex_start ( state, letters.get ( ), letters.size ( ), "", nullptr );
	state.quiet = true;

	while ( code::lex ( state, one ) )
		out.push ( one );

}

void workshop::auditing_names ( const stock::text& folder, stock::list < stock::text >& names, stock::group < stock::text >& known ) {

	stock::list < os::folder_entry > files;
	stock::list < code::token > tokens;
	stock::text letters;

	os::folder_walk ( folder, files );

	for ( const os::folder_entry& one : files ) {

		if ( one.folder || !one.name.ends ( ".h" ) || !revising_load ( stock::path_join ( folder, one.name ), letters ) )
			continue;

		auditing_tokens ( letters, tokens );

		for ( const code::token& token : tokens ) {

			stock::text name = token.kind == code::token_kind::NAME ? letters.part ( token.at, token.size ) : stock::text ( );

			if ( !name.empty ( ) && known.add ( name ) )
				names.push ( name );

		}

	}

}

int32_t workshop::auditing_apart ( const stock::text& a, const stock::text& b ) {

	int32_t row [ AUDITING_NAME_MOST + 1 ] = { };

	if ( a.size ( ) > AUDITING_NAME_MOST || b.size ( ) > AUDITING_NAME_MOST )
		return AUDITING_NAME_MOST;

	for ( int32_t i = 0; i <= b.size ( ); i++ )
		row [ i ] = i;

	for ( int32_t i = 1; i <= a.size ( ); i++ ) {

		int32_t corner = row [ 0 ];

		row [ 0 ] = i;

		for ( int32_t k = 1; k <= b.size ( ); k++ ) {

			int32_t above = row [ k ];

			row [ k ] = stock::min ( stock::min ( above, row [ k - 1 ] ) + 1, corner + ( a [ i - 1 ] == b [ k - 1 ] ? 0 : 1 ) );
			corner = above;

		}

	}

	return row [ b.size ( ) ];

}

stock::text workshop::auditing_nearest ( const stock::list < stock::text >& names, const stock::text& wanted ) {

	int32_t least = stock::max ( 1, wanted.size ( ) / 3 ) + 1;
	stock::text found;

	for ( const stock::text& name : names ) {

		if ( stock::abs ( name.size ( ) - wanted.size ( ) ) >= least )
			continue;

		int32_t apart = auditing_apart ( name, wanted );

		if ( apart >= least )
			continue;

		least = apart;
		found = name;

	}

	return found;

}

bool workshop::auditing_endless ( const stock::text& letters, const stock::list < code::token >& tokens, int32_t at ) {

	auto mark = [ & ] ( int32_t place, const char* what ) { return place < tokens.count ( ) && code::token_mark ( tokens [ place ], what ); };
	auto name = [ & ] ( int32_t place, const char* what ) { return place < tokens.count ( ) && tokens [ place ].kind == code::token_kind::NAME && code::token_is ( letters.get ( ), tokens [ place ], what ); };
	int32_t body = 0;

	if ( name ( at, "while" ) && mark ( at + 1, "(" ) && name ( at + 2, "true" ) && mark ( at + 3, ")" ) )
		body = at + 4;
	else if ( name ( at, "for" ) && mark ( at + 1, "(" ) && mark ( at + 2, ";" ) && mark ( at + 3, ";" ) && mark ( at + 4, ")" ) )
		body = at + 5;

	if ( body == 0 || !mark ( body, "{" ) )
		return false;

	int32_t depth = 0;

	for ( int32_t i = body; i < tokens.count ( ); i++ ) {

		depth += mark ( i, "{" ) ? 1 : mark ( i, "}" ) ? -1 : 0;

		if ( depth == 0 )
			return true;

		if ( name ( i, "break" ) || name ( i, "return" ) || name ( i, "goto" ) || name ( i, "throw" ) || name ( i, "co_await" ) || name ( i, "co_yield" ) || name ( i, "co_return" ) )
			return false;

	}

	return false;

}

bool workshop::auditing_lost ( const stock::text& letters, const stock::list < code::token >& tokens, int32_t at ) {

	if ( tokens [ at ].kind != code::token_kind::NAME || !code::token_is ( letters.get ( ), tokens [ at ], "static" ) )
		return false;

	for ( int32_t i = at + 1; i < tokens.count ( ); i++ ) {

		const code::token& one = tokens [ i ];

		if ( one.kind == code::token_kind::NAME && ( code::token_is ( letters.get ( ), one, "const" ) || code::token_is ( letters.get ( ), one, "constexpr" ) ) )
			return false;

		if ( code::token_mark ( one, "(" ) )
			return false;

		if ( code::token_mark ( one, ";" ) || code::token_mark ( one, "=" ) || code::token_mark ( one, "{" ) )
			return true;

	}

	return false;

}

void workshop::auditing_code_file ( const stock::text& path, const stock::text& letters, const stock::list < stock::text >& names, const stock::group < stock::text >& known, stock::list < audit_finding >& out ) {

	stock::list < code::token > tokens;

	auditing_tokens ( letters, tokens );

	for ( int32_t i = 0; i < tokens.count ( ); i++ ) {

		const code::token& one = tokens [ i ];
		audit_finding made;

		made.kind = audit_kind::CODE;
		made.place = path;
		made.line = one.line;

		if ( auditing_endless ( letters, tokens, i ) ) {

			made.title = "A loop that never ends";

		} else if ( auditing_lost ( letters, tokens, i ) ) {

			made.title = "A value that is lost when the code reloads";

		} else if ( !names.empty ( ) && one.kind == code::token_kind::NAME && code::token_is ( letters.get ( ), one, "lathe" ) && i + 2 < tokens.count ( ) && code::token_mark ( tokens [ i + 1 ], "::" ) && tokens [ i + 2 ].kind == code::token_kind::NAME && !( i > 0 && code::token_mark ( tokens [ i - 1 ], "::" ) ) ) {

			stock::text name = letters.part ( tokens [ i + 2 ].at, tokens [ i + 2 ].size );

			if ( known.has ( name ) )
				continue;

			stock::text near = auditing_nearest ( names, name );

			made.title = "The SDK has no such name";
			made.line = tokens [ i + 2 ].line;
			made.words = near.empty ( ) ? name : stock::writer ( ).add ( name ).add ( " \xE2\x86\x92 " ).add ( near ).take ( );

			if ( !near.empty ( ) )
				made.fix = action_line ( "code_swap" ).text ( "file", path ).number ( "line", made.line ).text ( "from", name ).text ( "to", near ).take ( );

		} else {

			continue;

		}

		out.push ( stock::move ( made ) );

	}

}

void workshop::auditing_code ( const stock::text& root, stock::list < audit_finding >& out ) {

	stock::list < os::folder_entry > files;
	stock::list < stock::text > names;
	stock::group < stock::text > known;
	stock::text sdk;
	stock::text letters;
	int32_t read = 0;

	if ( code::build_sdk_folder ( sdk ) )
		auditing_names ( sdk, names, known );

	os::folder_walk ( root, files );
	os::folder_sort ( files );

	for ( const os::folder_entry& one : files ) {

		bool hidden = one.name.starts ( "." ) || one.name.find ( "/." ) >= 0 || one.name.find ( "\\." ) >= 0;
		stock::text whole = stock::path_join ( root, one.name );

		if ( one.folder || hidden || ( !one.name.ends ( ".cpp" ) && !one.name.ends ( ".h" ) ) || read >= AUDITING_FILES_MOST || !revising_load ( whole, letters ) )
			continue;

		read++;
		auditing_code_file ( querying_relative ( root, whole ), letters, names, known, out );

	}

}

stock::text workshop::auditing_stamp ( const project& game ) {

	return content::speaking_is ( game.cache ) ? stock::text ( ) : stock::path_join ( project_cache ( game ), stock::text ( AUDITING_STAMP ) );

}

bool workshop::auditing_renewed ( const project& game ) {

	stock::text path = auditing_stamp ( game );
	stock::text words;

	return !path.empty ( ) && revising_load ( path, words ) && !words.empty ( ) && words.size ( ) < AUDITING_STAMP_MOST && !( words == stock::writer ( ).natural ( LATHE_SDK_VERSION ).take ( ) );

}

bool workshop::auditing_run ( action_context& at, const action_values&, action_result& out ) {

	stock::list < audit_finding > found;
	stock::text root = browsing_root ( *at.game );
	stock::writer lines;
	int32_t fixes = 0;

	auditing_scene ( *at.doc->in, found );

	if ( !auditing_files ( at, found, out.message ) )
		return false;

	auditing_code ( root, found );

	for ( const audit_finding& one : found ) {

		lines.add ( auditing_kind_name ( one.kind ) ).letter ( '\t' ).add ( one.title ).letter ( '\t' ).add ( one.place );

		if ( one.id )
			lines.add ( " @" ).natural ( one.id );
		else if ( one.line > 0 )
			lines.letter ( ':' ).number ( one.line );

		lines.letter ( '\t' ).add ( one.words ).letter ( '\t' ).add ( one.fix ).letter ( '\n' );
		fixes += one.fix.empty ( ) ? 0 : 1;

	}

	stock::text stamp = auditing_stamp ( *at.game );
	stock::text version = stock::writer ( ).natural ( LATHE_SDK_VERSION ).take ( );

	if ( !stamp.empty ( ) && os::folder_ready ( stock::path_parent ( stamp ) ) )
		os::file_save ( stamp, version.get ( ), version.size ( ) );

	out.value = lines.take ( );
	out.message = stock::writer ( ).number ( found.count ( ) ).add ( found.count ( ) == 1 ? " thing to look at, " : " things to look at, " ).number ( fixes ).add ( " with a fix" ).take ( );

	if ( at.auditing ) {

		at.auditing->found = stock::move ( found );
		at.auditing->root = root;
		at.auditing->ran = true;
		at.auditing->renewed = false;

		if ( at.layout )
			dock_show ( *at.layout, static_cast < int32_t > ( dock_view::CHECKUP ) );

	}

	return true;

}

bool workshop::auditing_swap ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = stock::path_normalize ( stock::text ( given.get ( "file" ) ) );
	stock::text full = browsing_place ( *at.game, path );
	stock::text from ( given.get ( "from" ) );
	stock::text to ( given.get ( "to" ) );
	const char* wanted = given.get ( "line" );
	stock::list < code::token > tokens;
	stock::text before;
	stock::writer after;
	int64_t line = 0;
	int32_t kept = 0;
	int32_t count = 0;

	stock::scan_number ( wanted, stock::length ( wanted ), line );

	if ( ( !path.ends ( ".cpp" ) && !path.ends ( ".h" ) ) || !stock::path_holds ( stock::path_normalize ( browsing_root ( *at.game ) ), stock::path_normalize ( full ) ) || !revising_load ( full, before ) ) {

		out.message = stock::writer ( ).add ( path ).add ( " is no code file of the game that can be read" ).take ( );

		return false;

	}

	bool plain = !to.empty ( ) && code::name_first ( to [ 0 ] );

	for ( int32_t i = 0; i < to.size ( ); i++ )
		plain = plain && code::name_letter ( to [ i ] );

	if ( !plain ) {

		out.message = stock::text ( "to has to be a plain name" );

		return false;

	}

	auditing_tokens ( before, tokens );

	for ( const code::token& one : tokens ) {

		if ( one.kind != code::token_kind::NAME || one.line != line || !code::token_is ( before.get ( ), one, from.get ( ) ) )
			continue;

		after.add ( before.part ( kept, one.at - kept ) ).add ( to );
		kept = one.at + one.size;
		count++;

	}

	after.add ( before.part ( kept, before.size ( ) - kept ) );

	if ( count == 0 ) {

		out.message = stock::writer ( ).add ( from ).add ( " is not on line " ).number ( line ).add ( " of " ).add ( path ).take ( );

		return false;

	}

	if ( !journal_file ( *at.doc, path.get ( ), before, after.take ( ), machining_write, "Swap a name in code" ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.message = stock::writer ( ).add ( from ).add ( " is now " ).add ( to ).take ( );

	return true;

}