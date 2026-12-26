#include "workshop/layers/layers.h"
#include "workshop/retaking/retaking.h"
#include "workshop/browsing/browsing.h"
#include "workshop/making/making.h"
#include "workshop/sheets/sheets.h"
#include "workshop/journal/journal.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::layers_register ( action_registry& registry ) {

	actions_row ( registry, {
		.name = "entity_create_layers",
		.title = "Create from layered art",
		.description = "Makes a 2D entity named after a Photoshop file with one sprite for each visible layer under it, each showing its layer where it sits on the canvas and drawn in the file's order, and one entity for each group holding its layers. It is selected and is one step.",
		.keywords = "photoshop psd psb layers character rig parts sprites import place add",
		.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
		.run = retaking_layers,
		.arguments = {
			{ .name = "path", .tip = "A Photoshop file (.psd or .psb) in the game's folder, relative to it", .required = true },
			{ .name = "pixels", .kind = argument_kind::NUMBER, .tip = "How many of the file's pixels make one unit", .fallback = "100" },
			{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
			{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
			{ .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity to make it under, as @id; none for the top", .fallback = "none" }
		}
	} );

}

stock::text workshop::layers_part ( const image::psd_file& file, int32_t layer ) {

	const image::psd_layer& one = file.layers [ layer ];
	int32_t same = 0;

	for ( const image::psd_layer& other : file.layers )
		if ( other.section != PSD_SECTION_END && other.name == one.name )
			same++;

	if ( same == 1 && !one.name.empty ( ) && one.name.find ( "#" ) < 0 && !one.name.starts ( "@" ) )
		return stock::writer ( ).add ( "#layer=" ).add ( one.name ).take ( );

	return stock::writer ( ).add ( "#layer=@" ).number ( layer ).take ( );

}

bool workshop::layers_create ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t parent = actions_id ( given.get ( "parent" ) );
	layers_work work;

	if ( !layers_read ( at, given, work, out.message ) )
		return false;

	uint64_t top = journal_create ( *at.doc );
	stock::writer place;
	const char* x = given.get ( "x" );
	const char* y = given.get ( "y" );

	place.add ( x && x [ 0 ] ? x : "0" ).letter ( ' ' ).add ( y && y [ 0 ] ? y : "0" ).add ( " 0" );

	bool fine = entity_filler ( *at.doc, top ).text ( "name.value", stock::path_stem ( work.relative ) ).set ( "position.value", place.get ( ) ).fine;

	if ( !fine || ( parent && !journal_move ( *at.doc, top, parent, 0 ) ) || !layers_make ( *at.doc, work, top ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::writer ( ).letter ( '@' ).natural ( top ).take ( );
	out.message = layers_told ( work );

	return true;

}

bool workshop::layers_read ( const action_context& at, const action_values& given, layers_work& work, stock::text& why ) {

	const char* path = given.get ( "path" );
	stock::text root = browsing_root ( *at.game );
	stock::list < uint8_t > bytes;
	stock::text wrong;
	int64_t size = 0;

	if ( !path || !making_relative ( root, stock::text ( path ), work.relative ) ) {

		why = stock::writer ( ).add ( "the file must be inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	if ( !sheets_pixels ( given, LAYERS_PIXELS, work.pixels, why ) )
		return false;

	stock::text full = stock::path_join ( root, work.relative );

	if ( os::file_size ( full, size ) == os::file_error::NONE && size > LAYERS_FILE_MOST ) {

		why = stock::writer ( ).add ( work.relative ).add ( " is " ).bytes ( size ).add ( "; layered art is at most " ).bytes ( LAYERS_FILE_MOST ).take ( );

		return false;

	}

	if ( size <= 0 || os::file_load ( full, bytes ) != os::file_error::NONE || !image::psd_read ( bytes.data ( ), bytes.count ( ), work.file, wrong ) ) {

		why = stock::writer ( ).add ( "the file cannot be read: " ).add ( wrong.empty ( ) ? "it is not there" : wrong.get ( ) ).take ( );

		return false;

	}

	return true;

}

bool workshop::layers_make ( document& doc, layers_work& work, uint64_t top ) {

	const image::psd_file& file = work.file;
	stock::list < uint64_t > made;
	stock::list < int32_t > children;
	int32_t under_top = 0;

	made.fill ( file.layers.count ( ), 0 );
	children.fill ( file.layers.count ( ), 0 );

	for ( int32_t i = file.layers.count ( ) - 1; i >= 0; i-- ) {

		const image::psd_layer& one = file.layers [ i ];
		bool folder = one.section == PSD_SECTION_OPEN || one.section == PSD_SECTION_CLOSED;
		bool empty = one.right <= one.left || one.bottom <= one.top;

		if ( one.section == PSD_SECTION_END || !image::psd_shown ( file, i ) || ( !folder && empty ) )
			continue;

		uint64_t holder = one.parent >= 0 && made [ one.parent ] ? made [ one.parent ] : top;
		int32_t& order = one.parent >= 0 && made [ one.parent ] ? children [ one.parent ] : under_top;
		uint64_t id = journal_create ( doc );
		entity_filler filled ( doc, id );

		made [ i ] = id;
		filled.text ( "name.value", one.name.empty ( ) ? stock::text ( folder ? "Group" : "Layer" ) : one.name );

		if ( folder ) {

			filled.set ( "position.value", "0 0 0" );
			work.groups++;

		} else {

			layers_sprite ( filled, work, i );

		}

		if ( !filled.under ( holder, order ).fine )
			return false;

		order++;

	}

	return true;

}

void workshop::layers_sprite ( entity_filler& filled, layers_work& work, int32_t layer ) {

	const image::psd_file& file = work.file;
	const image::psd_layer& one = file.layers [ layer ];
	double width = static_cast < double > ( one.right - one.left );
	double height = static_cast < double > ( one.bottom - one.top );
	double x = static_cast < double > ( one.left ) + width * 0.5 - static_cast < double > ( file.width ) * 0.5;
	double y = static_cast < double > ( file.height ) * 0.5 - static_cast < double > ( one.top ) - height * 0.5;
	stock::writer tint;

	tint.add ( "1 1 1 " ).real ( static_cast < double > ( image::psd_strength ( file, layer ) ) );
	filled.place ( "position.value", x / work.pixels, y / work.pixels, static_cast < double > ( layer ) * LAYERS_DEPTH_STEP );
	filled.text ( "sprite_2d.picture", stock::writer ( ).add ( work.relative ).add ( layers_part ( file, layer ) ).take ( ) );
	filled.set ( "sprite_2d.color", tint.get ( ) ).pair ( "sprite_2d.size", width / work.pixels, height / work.pixels ).truth ( "sprite_2d.smooth", true );
	work.sprites++;

	if ( one.blend != image::blend_mode::NORMAL && one.blend != image::blend_mode::PASS_THROUGH )
		work.blended++;

}

stock::text workshop::layers_told ( const layers_work& work ) {

	stock::writer said;

	said.add ( "made " ).add ( stock::path_stem ( work.relative ) ).add ( " from " ).number ( work.sprites ).add ( work.sprites == 1 ? " layer" : " layers" );

	if ( work.groups > 0 )
		said.add ( " in " ).number ( work.groups ).add ( work.groups == 1 ? " group" : " groups" );

	said.add ( ", " ).number ( work.file.width ).letter ( 'x' ).number ( work.file.height ).add ( " at " ).real ( work.pixels ).add ( " pixels a unit" );

	if ( work.blended > 0 )
		said.add ( "; " ).number ( work.blended ).add ( work.blended == 1 ? " layer uses a blend mode that sprites draw as normal" : " layers use blend modes that sprites draw as normal" );

	return said.take ( );

}