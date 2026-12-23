#include "workshop/surfacing/surfacing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/docking/docking.h"
#include "workshop/journal/journal.h"
#include "workshop/mixing/mixing.h"
#include "workshop/blanks/blanks.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::surfacing_register ( action_registry& registry ) {

	stock::writer fields;

	for ( int32_t i = 0; i < MATERIAL_FIELDS; i++ )
		fields.add ( i > 0 ? " " : "" ).add ( models::material_fields [ i ].name );

	stock::writer blanks;

	for ( const material_blank& one : material_blanks )
		blanks.add ( blanks.empty ( ) ? "" : " " ).add ( one.name );

	const uint32_t edits = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT;
	const argument_row path = { .name = "path", .tip = "The .material file in the game's folder", .required = true };
	const argument_row field = { .name = "field", .kind = argument_kind::CHOICE, .tip = "The part of the material", .required = true, .choices = fields.get ( ) };
	const action_row rows [ ] = {
		{
			.name = "material_new",
			.title = "New material",
			.description = "Writes a new .material file and shows it in the Material view. Made from another material, it takes everything it does not set itself from that one. A starter gives it a finished look to change, with a graph or code beside it where the look needs one.",
			.menu = "Game/New material",
			.keywords = "material surface create shader color metal rough instance starter example template cloth water screen",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = surfacing_new,
			.arguments = { { .name = "path", .tip = "Where it goes in the game's folder, ending .material", .required = true }, { .name = "from", .tip = "A material to make it from; none for the plain one" }, { .name = "starter", .kind = argument_kind::CHOICE, .tip = "A finished look to begin with; none for a plain one", .choices = blanks.get ( ) } }
		},
		{
			.name = "material_set",
			.title = "Change material",
			.description = "Sets one part of a material: numbers separated by spaces, a picture's path, or a word. Everything that wears the material changes with it. It is one step.",
			.keywords = "material color picture metal rough glow bumps tiling blend cutout",
			.needs = edits,
			.run = surfacing_set,
			.arguments = { path, field, { .name = "value", .tip = "The new value; an empty one takes a picture away. After numbers, shared and a name follows a shared value of the scene" } }
		},
		{
			.name = "material_clear",
			.title = "Clear part of material",
			.description = "Takes one part out of a material's file, so it comes from the material it is made from, or is plain. It is one step.",
			.keywords = "material reset default inherit revert",
			.needs = edits,
			.run = surfacing_clear,
			.arguments = { path, field }
		},
		{
			.name = "material_code",
			.title = "Paint material with code",
			.description = "Names the .shade file whose paint function changes the material at each pixel, or none. It is one step.",
			.keywords = "material shader code shade custom hand-written",
			.needs = edits,
			.run = surfacing_code,
			.arguments = { path, { .name = "value", .tip = "The .shade file in the game's folder; none to paint without code" } }
		},
		{
			.name = "material_knob",
			.title = "Change value of material code",
			.description = "Sets a number, color or picture that a material's code reads, or takes it out. It is one step.",
			.keywords = "material shader parameter uniform value picture",
			.needs = edits,
			.run = surfacing_knob,
			.arguments = { path, { .name = "name", .tip = "The name it has in the .shade file", .required = true }, { .name = "value", .tip = "Up to four numbers separated by spaces, or a picture's path; none takes it out. After numbers, shared and a name follows a shared value of the scene" } }
		},
		{
			.name = "material_from",
			.title = "Make material from another",
			.description = "Changes which material this one is made from, or none. It is one step.",
			.keywords = "material parent instance inherit",
			.needs = edits,
			.run = surfacing_from,
			.arguments = { path, { .name = "from", .tip = "The other .material file; none to stand alone" } }
		},
		{
			.name = "material_use",
			.title = "Use material",
			.description = "Puts a material on an entity's mesh or model, or on what it draws in 2D. It is one step.",
			.keywords = "material apply assign mesh model entity",
			.needs = edits | ACTION_NEEDS_STOPPED,
			.run = surfacing_use,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to wear it, as @id", .required = true }, path }
		},
		{
			.name = "material_open",
			.title = "Open material",
			.description = "Shows a material in the Material view, on a ball in the light with its parts below.",
			.menu = "Game/Open material",
			.keywords = "material view edit show",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = surfacing_show,
			.arguments = { path }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::surfacing_named ( const stock::text& path, stock::text& why ) {

	if ( models::material_is ( path ) )
		return true;

	why = stock::text ( "a material's path ends in .material" );

	return false;

}

stock::text workshop::surfacing_within ( const project& game, const char* given ) {

	stock::text path ( given );
	stock::text within;

	return stock::path_is_absolute ( path ) && stock::path_holds ( browsing_root ( game ), stock::path_normalize ( path ) ) && stock::path_relative_to ( stock::path_normalize ( path ), browsing_root ( game ), within ) ? within : path;

}

bool workshop::surfacing_open ( const action_context& at, const action_values& given, surfacing_edit& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	out.path = stock::text ( given.get ( "path" ) );
	out.file = browsing_place ( *at.game, out.path );

	if ( !surfacing_named ( out.path, why ) )
		return false;

	if ( os::file_load ( out.file, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "there is no material at " ).add ( out.path ).add ( "; material_new makes one" ).take ( );

		return false;

	}

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return models::material_parse ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::surfacing_store ( action_context& at, const surfacing_edit& edit, const char* title, action_result& out ) {

	stock::text after = models::material_text ( edit.made );

	out.value = edit.path;

	if ( after == edit.before || journal_file ( *at.doc, edit.file.get ( ), edit.before, after, mixing_write, title ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

bool workshop::surfacing_new ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path ( given.get ( "path" ) );
	stock::text file = browsing_place ( *at.game, path );
	stock::list < stock::text > files;
	models::material made;
	models::material parent;

	made.from = stock::text ( given.get ( "from" ) );

	const material_blank* blank = blanks_find ( stock::text ( given.get ( "starter" ) ) );

	if ( blank && !made.from.empty ( ) ) {

		out.message = stock::text ( "a material starts from another or from a starter, not both" );

		return false;

	}

	if ( !surfacing_named ( path, out.message ) || ( !made.from.empty ( ) && !models::material_load ( browsing_root ( *at.game ), made.from, parent, files, out.message ) ) )
		return false;

	if ( os::file_exists ( file ) ) {

		out.message = stock::writer ( ).add ( "there is already a " ).add ( path ).take ( );

		return false;

	}

	os::folder_create ( stock::path_parent ( file ) );

	if ( !( blank ? blanks_write ( *blank, browsing_root ( *at.game ), path, out.message ) : mixing_write ( file, models::material_text ( made ), out.message ) ) || !surfacing_show ( at, given, out ) )
		return false;

	out.message = stock::writer ( ).add ( "made " ).add ( path ).take ( );

	return true;

}

bool workshop::surfacing_set ( action_context& at, const action_values& given, action_result& out ) {

	surfacing_edit edit;
	models::material read;
	stock::lines_writer line;
	int32_t field = models::material_field_find ( given.get ( "field" ) );
	stock::text value ( given.get ( "value" ) );

	if ( !surfacing_open ( at, given, edit, out.message ) )
		return false;

	line.out.add ( "lathe material 1\n" );
	stock::lines_word ( line, models::material_fields [ field ].name );

	if ( models::material_names_file ( models::material_fields [ field ].kind ) )
		stock::lines_text ( line, value.get ( ), value.size ( ) );
	else
		line.out.letter ( ' ' ).add ( value );

	stock::lines_end ( line );

	if ( value.find ( "\n" ) >= 0 || !models::material_parse ( line.out.get ( ), line.out.size ( ), read, out.message ) ) {

		out.message = stock::writer ( ).add ( given.get ( "field" ) ).add ( " cannot be " ).add ( value.empty ( ) ? stock::text ( "nothing" ) : value ).take ( );

		return false;

	}

	const models::material_link* link = models::material_link_find ( read, stock::text ( given.get ( "field" ) ) );

	models::material_field_copy ( read, field, edit.made );
	models::material_link_put ( edit.made, stock::text ( given.get ( "field" ) ), link ? link->value : stock::text ( ) );
	edit.made.set |= 1ull << field;
	out.message = stock::writer ( ).add ( "changed " ).add ( given.get ( "field" ) ).add ( " of " ).add ( edit.path ).take ( );

	return surfacing_store ( at, edit, "Change material", out );

}

bool workshop::surfacing_code ( action_context& at, const action_values& given, action_result& out ) {

	surfacing_edit edit;

	if ( !surfacing_open ( at, given, edit, out.message ) )
		return false;

	edit.made.code = stock::text ( given.get ( "value" ) );

	if ( !edit.made.code.empty ( ) && !os::file_exists ( browsing_place ( *at.game, edit.made.code ) ) ) {

		out.message = stock::writer ( ).add ( "there is no code at " ).add ( edit.made.code ).take ( );

		return false;

	}

	out.message = edit.made.code.empty ( ) ? stock::writer ( ).add ( edit.path ).add ( " is painted without code" ).take ( ) : stock::writer ( ).add ( edit.path ).add ( " is painted by " ).add ( edit.made.code ).take ( );

	return surfacing_store ( at, edit, "Paint material with code", out );

}

bool workshop::surfacing_knob ( action_context& at, const action_values& given, action_result& out ) {

	surfacing_edit edit;
	models::material read;
	stock::text name ( given.get ( "name" ) );
	stock::text value ( given.get ( "value" ) );

	if ( !surfacing_open ( at, given, edit, out.message ) )
		return false;

	for ( int32_t i = edit.made.knobs.count ( ) - 1; value.empty ( ) && i >= 0; i-- )
		if ( edit.made.knobs [ i ].name == name )
			edit.made.knobs.remove ( i );

	if ( value.empty ( ) )
		models::material_link_put ( edit.made, name, value );

	if ( !value.empty ( ) ) {

		stock::text numbers = stock::writer ( ).add ( "lathe material 1\nset " ).add ( name ).letter ( ' ' ).add ( value ).letter ( '\n' ).take ( );
		stock::lines_writer words;

		words.out.add ( "lathe material 1\nset " ).add ( name );
		words.started = true;
		stock::lines_text ( words, value.get ( ), value.size ( ) );
		stock::lines_end ( words );

		if ( name.find ( " " ) >= 0 || value.find ( "\n" ) >= 0 || ( !models::material_parse ( numbers.get ( ), numbers.size ( ), read, out.message ) && !models::material_parse ( words.out.get ( ), words.out.size ( ), read, out.message ) ) ) {

			out.message = stock::writer ( ).add ( name ).add ( " cannot be " ).add ( value ).take ( );

			return false;

		}

		const models::material_link* link = models::material_link_find ( read, name );

		models::material_knob_put ( edit.made, read.knobs [ 0 ] );
		models::material_link_put ( edit.made, name, link ? link->value : stock::text ( ) );

	}

	out.message = stock::writer ( ).add ( value.empty ( ) ? "cleared " : "changed " ).add ( name ).add ( " of " ).add ( edit.path ).take ( );

	return surfacing_store ( at, edit, "Change value of material code", out );

}

bool workshop::surfacing_clear ( action_context& at, const action_values& given, action_result& out ) {

	surfacing_edit edit;

	if ( !surfacing_open ( at, given, edit, out.message ) )
		return false;

	edit.made.set &= ~( 1ull << models::material_field_find ( given.get ( "field" ) ) );
	models::material_link_put ( edit.made, stock::text ( given.get ( "field" ) ), stock::text ( ) );
	out.message = stock::writer ( ).add ( "cleared " ).add ( given.get ( "field" ) ).add ( " of " ).add ( edit.path ).take ( );

	return surfacing_store ( at, edit, "Clear part of material", out );

}

bool workshop::surfacing_from ( action_context& at, const action_values& given, action_result& out ) {

	surfacing_edit edit;
	models::material parent;
	stock::list < stock::text > files;

	if ( !surfacing_open ( at, given, edit, out.message ) )
		return false;

	edit.made.from = stock::text ( given.get ( "from" ) );

	if ( !edit.made.from.empty ( ) && !models::material_load ( browsing_root ( *at.game ), edit.made.from, parent, files, out.message ) )
		return false;

	if ( files.find ( stock::path_normalize ( edit.file ) ) >= 0 ) {

		out.message = stock::writer ( ).add ( edit.made.from ).add ( " is itself made from " ).add ( edit.path ).take ( );

		return false;

	}

	out.message = edit.made.from.empty ( ) ? stock::writer ( ).add ( edit.path ).add ( " stands alone" ).take ( ) : stock::writer ( ).add ( edit.path ).add ( " is made from " ).add ( edit.made.from ).take ( );

	return surfacing_store ( at, edit, "Make material from another", out );

}

bool workshop::surfacing_flat ( const world::world& in, world::entity one ) {

	const int32_t drawn [ 6 ] = { in.types.shape_2d, in.types.sprite_2d, in.types.tile_map_2d, in.types.grains_2d, in.types.ribbon_2d, in.types.material_2d };

	for ( int32_t type : drawn )
		if ( world::world_has ( in, one, type ) )
			return !world::world_has ( in, one, in.types.flat_3d );

	return false;

}

bool workshop::surfacing_use ( action_context& at, const action_values& given, action_result& out ) {

	surfacing_edit edit;

	if ( !surfacing_open ( at, given, edit, out.message ) )
		return false;

	uint64_t id = actions_id ( given.get ( "id" ) );

	if ( !journal_set ( *at.doc, id, surfacing_flat ( *at.doc->in, journal_entity ( *at.doc, id ) ) ? "material_2d.file" : "material_3d.file", actions_quoted ( edit.path ).get ( ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::text ( given.get ( "id" ) );
	out.message = stock::writer ( ).add ( "it wears " ).add ( edit.path ).take ( );

	return true;

}

bool workshop::surfacing_show ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = surfacing_within ( *at.game, given.get ( "path" ) );

	if ( !surfacing_named ( path, out.message ) )
		return false;

	if ( at.surfacing )
		at.surfacing->path = path;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::MATERIAL ) );

	out.value = path;
	out.message = stock::writer ( ).add ( "showing " ).add ( path ).take ( );

	return true;

}

int64_t workshop::surfacing_stamp ( const surfacing_sheet& sheet ) {

	int64_t sum = 0;

	for ( const stock::text& file : sheet.files ) {

		os::file_facts facts;

		if ( os::file_look ( file, facts ) == os::file_error::NONE )
			sum = sum * 31 + facts.modified + facts.size;

	}

	return sum;

}

void workshop::surfacing_look ( surfacing_sheet& sheet, const project* game ) {

	if ( !game || sheet.path.empty ( ) )
		return;

	if ( sheet.path == sheet.shown && surfacing_stamp ( sheet ) == sheet.stamp )
		return;

	stock::list < uint8_t > bytes;

	sheet.shown = sheet.path;
	sheet.files.clear ( );
	sheet.problem = stock::text ( );
	sheet.paint = graphics::paint_program ( );

	if ( models::material_load ( browsing_root ( *game ), sheet.path, sheet.laid, sheet.files, sheet.problem ) && os::file_load ( sheet.files [ 0 ], bytes ) == os::file_error::NONE )
		models::material_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), sheet.own, sheet.problem );

	if ( sheet.problem.empty ( ) && ( !sheet.laid.code.empty ( ) || !sheet.laid.shading.empty ( ) ) ) {

		graphics::paints_compile ( browsing_root ( *game ), graphics::paints_ask ( sheet.laid ), graphics::paint_use::MESH, sheet.paint );

		for ( const stock::text& file : sheet.paint.files )
			sheet.files.push ( file );

	}

	sheet.stamp = surfacing_stamp ( sheet );

}