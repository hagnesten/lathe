#include "workshop/singles/singles.h"
#include "workshop/browsing/browsing.h"
#include "workshop/finding/finding.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "workshop/targeting/targeting.h"
#include "workshop/querying/querying.h"
#include "workshop/revising/revising.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/enrolling/enrolling.h"
#include "stock/formats/json/json.h"
#include "stock/formats/lines/lines.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

workshop::single_sheet::~single_sheet ( ) {

	singles_drop ( *this );

}

void workshop::singles_register ( action_registry& registry ) {

	const argument_row path = { .name = "path", .tip = "The object's .json file, named from the game's folder", .required = true };
	const argument_row field = { .name = "field", .tip = "The field's name; a dot reaches a value inside another, such as offset.x", .required = true };

	const action_row rows [ ] = {

		{
			.name = "object_create",
			.title = "New data object",
			.description = "Makes a file that holds one object of a struct whose lathe::row names a folder. Every field starts at what the code gives it.",
			.keywords = "data object asset file struct row new",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = singles_create,
			.arguments = {
				{ .name = "type", .tip = "The struct, such as weapon", .required = true },
				{ .name = "name", .tip = "The file's name without its ending; folders inside the struct's folder are fine. Empty takes the first free name", .fallback = "" },
				{ .name = "like", .tip = "The object to copy the values of", .fallback = "" }
			}
		},

		{
			.name = "object_set",
			.title = "Set a value of a data object",
			.description = "Changes one field in an object's file. A running game reads the change at once.",
			.keywords = "data object asset file field value edit",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = singles_set,
			.arguments = {
				path,
				field,
				{ .name = "values", .tip = "The field's values with spaces between them, or its words", .required = true }
			}
		},

		{
			.name = "object_reset",
			.title = "Reset a value of a data object",
			.description = "Takes a field out of an object's file, so it is what the code gives it again.",
			.keywords = "data object asset file field default revert",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = singles_reset,
			.arguments = { path, field }
		},

		{
			.name = "object_pick",
			.title = "Pick a file for a data object",
			.description = "Opens the finder to pick the file a field of an object holds, such as a picture, model or sound.",
			.keywords = "data object asset file field picker choose",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = singles_pick,
			.arguments = { path, field }
		},

		{
			.name = "object_show",
			.title = "Show data object",
			.description = "Shows an object's file in the inspector, to change it there.",
			.keywords = "data object asset file inspect open",
			.needs = ACTION_NEEDS_PROJECT | ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = singles_show,
			.arguments = { path }
		}

	};

	actions_rows ( registry, rows );

}

int32_t workshop::singles_type ( const world::type_registry& types, const stock::text& relative ) {

	for ( int32_t i = 0; i < types.types.count ( ); i++ ) {

		const world::type_record& one = types.types [ i ];

		if ( one.role == world::type_role::ROW && play::enrolling_apart ( one ) && play::enrolling_holds ( one, relative ) )
			return i;

	}

	return TYPES_NONE;

}

int32_t workshop::singles_home ( const world::type_registry& types, const stock::text& folder, stock::text& inside ) {

	stock::text within = stock::writer ( ).add ( folder ).letter ( '/' ).take ( );
	int32_t only = TYPES_NONE;
	int32_t count = 0;

	inside = stock::text ( );

	for ( int32_t i = 0; i < types.types.count ( ); i++ ) {

		const world::type_record& one = types.types [ i ];

		if ( one.role != world::type_role::ROW || !play::enrolling_apart ( one ) )
			continue;

		if ( within.starts ( one.roster.get ( ) ) ) {

			inside = within.part ( one.roster.size ( ), within.size ( ) - one.roster.size ( ) );

			return i;

		}

		only = i;
		count++;

	}

	return count == 1 ? only : TYPES_NONE;

}

bool workshop::singles_look ( single_sheet& sheet, world::world& in, const stock::text& root, const stock::text& path ) {

	stock::text relative = querying_relative ( root, path );
	int32_t type = singles_type ( in.types, relative );
	os::file_facts facts;

	if ( type == TYPES_NONE || os::file_look ( path, facts ) != os::file_error::NONE ) {

		singles_drop ( sheet );
		sheet.seen = stock::text ( );

		return false;

	}

	const world::type_record& record = in.types.types [ type ];

	sheet.path = path;
	sheet.relative = relative;

	if ( sheet.seen == path && sheet.stamp == facts.modified && sheet.size == facts.size && sheet.layout == record.layout_hash )
		return true;

	stock::list < play::enroll_note > notes;

	singles_drop ( sheet );
	sheet.seen = path;
	sheet.stamp = facts.modified;
	sheet.size = facts.size;
	sheet.layout = record.layout_hash;

	if ( !singles_read ( path, sheet.file, sheet.problem ) )
		return true;

	sheet.made = play::enrolling_make ( in, type, sheet.file, notes );

	for ( const play::enroll_note& one : notes )
		if ( sheet.problem.empty ( ) || one.failed )
			sheet.problem = one.words;

	return true;

}

void workshop::singles_drop ( single_sheet& sheet ) {

	if ( sheet.made )
		stock::destroy ( sheet.made );

	sheet.made = nullptr;
	sheet.problem = stock::text ( );
	sheet.file = content::grid ( );

}

bool workshop::singles_place ( const action_context& at, const action_values& given, stock::text& path, stock::text& relative, int32_t& type, stock::text& why ) {

	stock::text root = browsing_root ( *at.game );
	stock::text named ( given.get ( "path" ) );

	path = stock::path_normalize ( stock::path_is_absolute ( named ) ? named : stock::path_join ( root, named ) );
	relative = querying_relative ( root, path );
	type = at.doc && at.doc->in ? singles_type ( at.doc->in->types, relative ) : TYPES_NONE;

	if ( type != TYPES_NONE )
		return true;

	why = stock::writer ( ).add ( named ).add ( " is in no folder that a struct's lathe::row names" ).take ( );

	return false;

}

bool workshop::singles_read ( const stock::text& path, content::grid& out, stock::text& why ) {

	stock::text words;
	content::grid_filler filler;

	out = content::grid ( );
	out.format = content::grid_format::JSON;
	filler.into = &out;

	if ( !revising_load ( path, words ) ) {

		why = stock::text ( "the file cannot be read" );

		return false;

	}

	if ( content::grids_read_object ( stock::path_stem ( path ), reinterpret_cast < const uint8_t* > ( words.get ( ) ), words.size ( ), filler ) )
		return true;

	why = filler.problem;
	out = content::grid ( );

	return false;

}

bool workshop::singles_store ( action_context& at, const stock::text& path, const content::grid& made, const char* title, stock::text& why ) {

	stock::json_writer to;
	stock::list < int32_t > columns;

	for ( int32_t i = 1; i < made.columns.count ( ); i++ )
		columns.push ( i );

	to.pretty = true;
	content::grids_order ( made, columns );
	stock::json_begin_object ( to );
	content::grids_write_members ( made, made.rows [ 0 ], columns, 0, to );
	stock::json_end ( to );

	return revising_store ( at, path, stock::writer ( ).add ( to.out.get ( ), to.out.size ( ) ).letter ( '\n' ).take ( ), title, why );

}

bool workshop::singles_gives ( const content::grid& of, const stock::text& field ) {

	stock::text inside = stock::writer ( ).add ( field ).letter ( '.' ).take ( );

	for ( int32_t i = 1; i < of.columns.count ( ); i++ )
		if ( ( of.columns [ i ] == field || of.columns [ i ].starts ( inside.get ( ) ) ) && of.rows [ 0 ].cells [ i ].kind != content::grid_kind::NOTHING )
			return true;

	return false;

}

void workshop::singles_clear ( content::grid& of, const stock::text& field ) {

	stock::text inside = stock::writer ( ).add ( field ).letter ( '.' ).take ( );

	for ( int32_t i = of.columns.count ( ) - 1; i > 0; i-- ) {

		if ( !( of.columns [ i ] == field ) && !of.columns [ i ].starts ( inside.get ( ) ) )
			continue;

		of.columns.remove ( i );
		of.rows [ 0 ].cells.remove ( i );

	}

}

stock::text workshop::singles_plain ( const world::type_registry& types, const world::type_record& record, const stock::text& field, const stock::text& given ) {

	stock::lines_document read;
	int32_t index = 0;

	if ( given.starts ( "\"" ) && stock::lines_read ( given.get ( ), given.size ( ), read ) && read.tokens.count ( ) == 1 )
		return stock::text ( stock::lines_letters ( read, &read.tokens [ 0 ] ), read.tokens [ 0 ].text_size );

	for ( const world::field_record& one : record.fields )
		if ( one.name == field && one.count == 1 && !one.names.empty ( ) && stock::scan_number ( given.get ( ), given.size ( ), index ).used == given.size ( ) && index >= 0 && index < one.names.count ( ) )
			return one.names [ index ];

	return given;

}

void workshop::singles_named ( const world::type_registry& types, const stock::text& named, stock::list < int32_t >& out ) {

	stock::text inside = stock::writer ( ).add ( "::" ).add ( named ).take ( );

	out.clear ( );

	for ( int32_t i = 0; i < types.types.count ( ); i++ ) {

		const world::type_record& one = types.types [ i ];

		if ( one.role == world::type_role::ROW && play::enrolling_apart ( one ) && ( one.name == named || one.name.ends ( inside.get ( ) ) ) )
			out.push ( i );

	}

}

bool workshop::singles_create ( action_context& at, const action_values& given, action_result& out ) {

	stock::text named ( given.get ( "type" ) );
	stock::text name ( given.get ( "name" ) );
	stock::text like ( given.get ( "like" ) );
	stock::list < int32_t > types;
	content::grid made;

	if ( at.doc && at.doc->in )
		singles_named ( at.doc->in->types, named, types );

	if ( types.count ( ) != 1 ) {

		out.message = stock::writer ( ).add ( types.empty ( ) ? "no struct with a folder in its lathe::row is named " : "more than one struct is named " ).add ( named ).take ( );

		return false;

	}

	bool chosen = !name.empty ( ) && !name.ends ( "/" );

	if ( !chosen )
		name = stock::writer ( ).add ( name ).add ( "new" ).take ( );

	if ( name.starts ( "/" ) || name.find ( ".." ) >= 0 || name.find ( ":" ) >= 0 || name.find ( "\\" ) >= 0 || name.find ( "\"" ) >= 0 ) {

		out.message = stock::writer ( ).add ( name ).add ( " cannot name an object" ).take ( );

		return false;

	}

	const world::type_record& record = at.doc->in->types.types [ types [ 0 ] ];
	stock::text root = browsing_root ( *at.game );
	stock::text relative = play::enrolling_file ( record, name );
	stock::text path = stock::path_join ( root, relative );

	for ( int32_t i = 2; os::file_exists ( path ) && !chosen; i++ ) {

		relative = play::enrolling_file ( record, stock::writer ( ).add ( name ).letter ( ' ' ).number ( i ).take ( ) );
		path = stock::path_join ( root, relative );

	}

	if ( os::file_exists ( path ) ) {

		out.message = stock::writer ( ).add ( relative ).add ( " is there already" ).take ( );

		return false;

	}

	if ( !like.empty ( ) && !singles_read ( stock::path_join ( root, play::enrolling_file ( record, like ) ), made, out.message ) )
		return false;

	if ( like.empty ( ) ) {

		made.format = content::grid_format::JSON;
		made.columns.push ( stock::text ( GRIDS_FILE ) );
		made.rows.emplace ( );
		made.rows [ 0 ].cells.emplace ( );

	}

	if ( !os::folder_ready ( stock::path_parent ( path ) ) ) {

		out.message = stock::writer ( ).add ( "cannot make the folder " ).add ( stock::path_parent ( relative ) ).take ( );

		return false;

	}

	if ( !singles_store ( at, path, made, "New data object", out.message ) )
		return false;

	if ( at.single )
		*at.single = path;

	out.message = stock::writer ( ).add ( "made " ).add ( relative ).take ( );

	return true;

}

bool workshop::singles_set ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	stock::text relative;
	stock::text words;
	stock::text why;
	stock::text field ( given.get ( "field" ) );
	content::grid read;
	play::enroll_column column;
	int32_t type = TYPES_NONE;

	if ( !singles_place ( at, given, path, relative, type, out.message ) || !singles_read ( path, read, out.message ) || !revising_load ( path, words ) )
		return false;

	const world::type_record& record = at.doc->in->types.types [ type ];

	if ( !content::grids_rewrites ( read.format, words.get ( ), words.size ( ), out.message ) )
		return false;

	if ( !play::enrolling_column ( at.doc->in->types, record, field, 0, 0, column ) ) {

		out.message = stock::writer ( ).add ( record.name ).add ( " has no field " ).add ( field ).take ( );

		return false;

	}

	content::grid_cell cell;
	stock::list < uint8_t > tried;
	bool label = column.parts.count ( ) == 1 && column.parts [ 0 ].field.kind == world::field_kind::LABEL;

	cell.words = singles_plain ( at.doc->in->types, record, field, stock::text ( given.get ( "values" ) ) );
	cell.kind = content::grid_kind::TEXT;
	tried.fill ( record.size, 0 );

	if ( !label && !play::enrolling_cell ( *at.doc->in, column, cell, tried.data ( ), why ) ) {

		out.message = stock::writer ( ).add ( field ).letter ( ' ' ).add ( why ).take ( );

		return false;

	}

	if ( column.parts.count ( ) == 1 && column.parts [ 0 ].field.kind == world::field_kind::BOOLEAN ) {

		cell.words = stock::text ( tried [ column.parts [ 0 ].offset ] ? "true" : "false" );
		cell.kind = content::grid_kind::TRUTH;

	} else if ( column.parts.count ( ) == 1 && !label && column.parts [ 0 ].field.names.empty ( ) && column.parts [ 0 ].field.kind != world::field_kind::ASSET ) {

		cell.kind = content::grid_kind::NUMBER;

	}

	int32_t place = content::grids_column ( read, field );

	if ( place < 0 ) {

		singles_clear ( read, field );
		place = read.columns.count ( );
		read.columns.push ( field );
		read.rows [ 0 ].cells.emplace ( );

	}

	read.rows [ 0 ].cells [ place ] = cell;

	if ( !singles_store ( at, path, read, "Change a data object", out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "set " ).add ( field ).add ( " of " ).add ( play::enrolling_key ( record, relative ) ).add ( " to " ).add ( cell.words ).take ( );

	return true;

}

bool workshop::singles_reset ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	stock::text relative;
	stock::text words;
	stock::text field ( given.get ( "field" ) );
	content::grid read;
	int32_t type = TYPES_NONE;

	if ( !singles_place ( at, given, path, relative, type, out.message ) || !singles_read ( path, read, out.message ) || !revising_load ( path, words ) )
		return false;

	if ( !content::grids_rewrites ( read.format, words.get ( ), words.size ( ), out.message ) )
		return false;

	if ( !singles_gives ( read, field ) ) {

		out.message = stock::writer ( ).add ( field ).add ( " is what the code gives already" ).take ( );

		return false;

	}

	singles_clear ( read, field );

	if ( !singles_store ( at, path, read, "Reset a data object", out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "reset " ).add ( field ).add ( " of " ).add ( play::enrolling_key ( at.doc->in->types.types [ type ], relative ) ).take ( );

	return true;

}

bool workshop::singles_pick ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	stock::text relative;
	stock::text field ( given.get ( "field" ) );
	play::enroll_column column;
	int32_t type = TYPES_NONE;

	if ( !singles_place ( at, given, path, relative, type, out.message ) )
		return false;

	const world::type_record& record = at.doc->in->types.types [ type ];
	bool found = play::enrolling_column ( at.doc->in->types, record, field, 0, 0, column ) && column.parts.count ( ) == 1;

	if ( !found || column.parts [ 0 ].field.kind != world::field_kind::ASSET || !at.reference || !at.finding ) {

		out.message = stock::writer ( ).add ( field ).add ( " of " ).add ( record.name ).add ( " holds no file to pick" ).take ( );

		return false;

	}

	find_target& target = *at.reference;

	target = find_target ( );
	target.active = true;
	target.object = relative;
	target.within = finding_within ( at.doc->in->types, column.parts [ 0 ].field );
	target.field = field;
	target.title = stock::writer ( ).add ( naming_label ( record.name.get ( ) ) ).letter ( ' ' ).add ( naming_label ( field.get ( ) ) ).take ( );
	target.kind = TARGETING_FILE;
	target.asset = column.parts [ 0 ].field.asset;
	*at.finding = true;
	out.message = stock::writer ( ).add ( "picking " ).add ( targeting_asset_name ( target.asset ) ).add ( " for " ).add ( field ).take ( );

	return true;

}

bool workshop::singles_show ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path;
	stock::text relative;
	int32_t type = TYPES_NONE;

	if ( !singles_place ( at, given, path, relative, type, out.message ) )
		return false;

	if ( !os::file_exists ( path ) || !at.single ) {

		out.message = stock::writer ( ).add ( relative ).add ( " is not there" ).take ( );

		return false;

	}

	*at.single = path;
	out.message = stock::writer ( ).add ( "showing " ).add ( relative ).take ( );

	return true;

}