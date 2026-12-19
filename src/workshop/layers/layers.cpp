#include "workshop/layers/layers.h"
#include "workshop/browsing/browsing.h"
#include "workshop/making/making.h"
#include "workshop/sheets/sheets.h"
#include "workshop/journal/journal.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::layers_register ( action_registry& registry ) {

	action_definition made;
	stock::text why;

	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "A Photoshop file (.psd or .psb) in the game's folder, relative to it", true, nullptr ) );
	made.arguments.push ( actions_argument ( "pixels", argument_kind::NUMBER, "How many of the file's pixels make one unit", false, "100" ) );
	made.arguments.push ( actions_argument ( "x", argument_kind::NUMBER, "Where across, in units", false, "0" ) );
	made.arguments.push ( actions_argument ( "y", argument_kind::NUMBER, "Where up, in units", false, "0" ) );
	made.arguments.push ( actions_argument ( "parent", argument_kind::ENTITY, "The entity to make it under, as @id; none for the top", false, "none" ) );
	made.name = stock::text ( "entity_create_layers" );
	made.title = stock::text ( "Create from layered art" );
	made.description = stock::text ( "Makes a 2D entity named after a Photoshop file with one sprite for each visible layer under it, each showing its layer where it sits on the canvas and drawn in the file's order, and one entity for each group holding its layers. It is selected and is one step." );
	made.keywords = stock::text ( "photoshop psd psb layers character rig parts sprites import place add" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT;
	made.journaled = true;
	made.run = layers_create;
	actions_register ( registry, made, why );

}

stock::text workshop::layers_part ( const image::psd_file& file, int32_t layer ) {

	const image::psd_layer& one = file.layers [ layer ];
	int32_t same = 0;

	for ( const image::psd_layer& other : file.layers )
		if ( other.section != PSD_SECTION_END && other.name == one.name )
			same++;

	if ( same == 1 && !one.name.empty ( ) && one.name.find ( "#" ) < 0 && !one.name.starts ( "@" ) )
		return stock::text ( stock::writer ( ).add ( "#layer=" ).add ( one.name ).get ( ) );

	return stock::text ( stock::writer ( ).add ( "#layer=@" ).number ( layer ).get ( ) );

}

bool workshop::layers_create ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	uint64_t parent = actions_id ( given.get ( "parent" ) );
	stock::text root = browsing_root ( *at.game );
	stock::text relative;
	stock::list < uint8_t > bytes;
	image::psd_file file;
	stock::text why;
	double pixels = LAYERS_PIXELS;
	int64_t size = 0;

	if ( !path || !making_relative ( root, stock::text ( path ), relative ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the file must be inside the game's folder, " ).add ( root ).get ( ) );

		return false;

	}

	if ( !sheets_pixels ( given, LAYERS_PIXELS, pixels, out.message ) )
		return false;

	stock::text full = stock::path_join ( root, relative );

	if ( os::file_size ( full, size ) != os::file_error::NONE || size <= 0 || size > LAYERS_FILE_MOST || os::file_load ( full, bytes ) != os::file_error::NONE || !image::psd_read ( bytes.data ( ), bytes.count ( ), file, why ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the file cannot be read: " ).add ( why.empty ( ) ? "it is not there" : why.get ( ) ).get ( ) );

		return false;

	}

	uint64_t top = journal_create ( *at.doc );
	stock::writer place;
	const char* x = given.get ( "x" );
	const char* y = given.get ( "y" );
	stock::list < uint64_t > made;
	stock::list < int32_t > children;
	int32_t sprites = 0;
	int32_t groups = 0;
	int32_t blended = 0;
	int32_t under_top = 0;

	place.add ( x && x [ 0 ] ? x : "0" ).letter ( ' ' ).add ( y && y [ 0 ] ? y : "0" ).add ( " 0" );
	made.fill ( file.layers.count ( ), 0 );
	children.fill ( file.layers.count ( ), 0 );

	bool fine = journal_set ( *at.doc, top, "name.value", sheets_quoted ( stock::path_stem ( relative ) ).get ( ) ) && journal_set ( *at.doc, top, "position.value", place.get ( ) );

	if ( fine && parent )
		fine = journal_move ( *at.doc, top, parent, 0 );

	for ( int32_t i = file.layers.count ( ) - 1; i >= 0 && fine; i-- ) {

		const image::psd_layer& one = file.layers [ i ];
		bool folder = one.section == PSD_SECTION_OPEN || one.section == PSD_SECTION_CLOSED;
		bool empty = one.right <= one.left || one.bottom <= one.top;

		if ( one.section == PSD_SECTION_END || !image::psd_shown ( file, i ) || ( !folder && empty ) )
			continue;

		uint64_t holder = one.parent >= 0 && made [ one.parent ] ? made [ one.parent ] : top;
		int32_t& order = one.parent >= 0 && made [ one.parent ] ? children [ one.parent ] : under_top;
		uint64_t id = journal_create ( *at.doc );
		stock::text named = one.name.empty ( ) ? stock::text ( folder ? "Group" : "Layer" ) : one.name;

		made [ i ] = id;
		fine = journal_set ( *at.doc, id, "name.value", sheets_quoted ( named ).get ( ) );

		if ( folder ) {

			fine = fine && journal_set ( *at.doc, id, "position.value", "0 0 0" );
			groups++;

		} else {

			double width = static_cast < double > ( one.right - one.left );
			double height = static_cast < double > ( one.bottom - one.top );
			double cx = static_cast < double > ( one.left ) + width * 0.5 - static_cast < double > ( file.width ) * 0.5;
			double cy = static_cast < double > ( file.height ) * 0.5 - static_cast < double > ( one.top ) - height * 0.5;
			stock::writer spot;
			stock::writer size_of;
			stock::writer tint;
			stock::text picture = stock::text ( stock::writer ( ).add ( relative ).add ( layers_part ( file, i ) ).get ( ) );

			spot.real ( cx / pixels ).letter ( ' ' ).real ( cy / pixels ).letter ( ' ' ).real ( static_cast < double > ( i ) * LAYERS_DEPTH_STEP );
			size_of.real ( width / pixels ).letter ( ' ' ).real ( height / pixels );
			tint.add ( "1 1 1 " ).real ( static_cast < double > ( one.opacity ) / 255.0 );
			fine = fine && journal_set ( *at.doc, id, "position.value", spot.get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.picture", sheets_quoted ( picture ).get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.color", tint.get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.size", size_of.get ( ) ) && journal_set ( *at.doc, id, "sprite_2d.smooth", "true" );
			sprites++;

			if ( one.blend != image::blend_mode::NORMAL && one.blend != image::blend_mode::PASS_THROUGH )
				blended++;

		}

		fine = fine && journal_move ( *at.doc, id, holder, order );
		order++;

	}

	if ( !fine ) {

		out.message = at.doc->problem;

		return false;

	}

	stock::writer said;

	said.add ( "made " ).add ( stock::path_stem ( relative ) ).add ( " from " ).number ( sprites ).add ( sprites == 1 ? " layer" : " layers" );

	if ( groups > 0 )
		said.add ( " in " ).number ( groups ).add ( groups == 1 ? " group" : " groups" );

	said.add ( ", " ).number ( file.width ).letter ( 'x' ).number ( file.height ).add ( " at " ).real ( pixels ).add ( " pixels a unit" );

	if ( blended > 0 )
		said.add ( "; " ).number ( blended ).add ( blended == 1 ? " layer uses a blend mode that sprites draw as normal" : " layers use blend modes that sprites draw as normal" );

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( top ).get ( ) );
	out.message = stock::text ( said.get ( ) );

	return true;

}