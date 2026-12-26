#include "workshop/landscaping/landscaping.h"
#include "workshop/browsing/browsing.h"
#include "workshop/journal/journal.h"
#include "workshop/making/making.h"
#include "workshop/naming/naming.h"
#include "workshop/measuring/measuring.h"
#include "workshop/rigging/rigging.h"
#include "play/drawing/drawing.h"
#include "play/heights/heights.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const workshop::landscape_look workshop::landscaping_looks [ LANDSCAPING_LOOKS ] = {
	{ "grass", { 0.29f, 0.42f, 0.17f }, 0.95f },
	{ "earth", { 0.42f, 0.31f, 0.21f }, 0.95f },
	{ "rock", { 0.47f, 0.46f, 0.44f }, 0.85f },
	{ "snow", { 0.92f, 0.94f, 0.97f }, 0.7f }
};

const char* const workshop::landscaping_modes [ SCULPTING_MODES ] = { "raise", "lower", "smooth", "flatten", "cut", "fill", "paint" };

void workshop::landscaping_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT;
	const argument_row ground = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the heights_3d, as @id", .required = true };
	const argument_row radius = { .name = "radius", .kind = argument_kind::NUMBER, .tip = "How far the brush reaches from its middle, in meters", .least = LANDSCAPING_RADIUS_LEAST, .most = LANDSCAPING_RADIUS_MOST };
	const argument_row layer = { .name = "layer", .kind = argument_kind::WHOLE, .tip = "What paint lays down: 1 to 3 are the material's layers, 0 is the material under them", .least = 0.0, .most = SCULPTING_LAYERS };
	const action_row rows [ ] = {
		{
			.name = "terrain_make",
			.title = "Create terrain",
			.description = "Makes ground that can be shaped with brushes: a picture of heights, a picture that says where each of three materials lies, the materials, and an entity that draws the ground and is solid. It is flat unless hills is above 0. It is selected and is one step.",
			.menu = "Entity/World/Terrain",
			.keywords = "terrain landscape ground hills mountains heightmap sculpt world land",
			.needs = editing,
			.run = landscaping_make,
			.arguments = {
				{ .name = "path", .tip = "The picture of heights to write, a .png in the game's folder; the other files stand beside it", .fallback = "terrain/ground.png" },
				{ .name = "width", .kind = argument_kind::NUMBER, .tip = "How wide and deep it is, in meters", .fallback = "200", .least = 1.0, .most = 100000.0 },
				{ .name = "height", .kind = argument_kind::NUMBER, .tip = "How far the highest ground can stand above the lowest, in meters", .fallback = "40", .least = 0.1, .most = 10000.0 },
				{ .name = "points", .kind = argument_kind::WHOLE, .tip = "How many heights there are along a side; 513 over 200 meters is one each 0.4 meters", .fallback = "513", .least = LANDSCAPING_POINTS_LEAST, .most = LANDSCAPING_POINTS_MOST },
				{ .name = "hills", .kind = argument_kind::NUMBER, .tip = "How high the hills it starts with are, as a share of the height", .fallback = "0", .least = 0.0, .most = 1.0 },
				{ .name = "apart", .kind = argument_kind::NUMBER, .tip = "How far one hill is from the next, in meters", .fallback = "60", .least = 0.1, .most = 100000.0 },
				{ .name = "seed", .kind = argument_kind::WHOLE, .tip = "Another number gives other hills", .fallback = "1", .least = 0.0, .most = 1000000.0 }
			}
		},
		{
			.name = "terrain_brush",
			.title = "Terrain brush",
			.description = "Takes up the brush that shapes or paints the selected ground in the 3D scene view, or puts it down when it is held and nothing changes. Shift turns raise and lower around. A drag is one step.",
			.menu = "Edit/Brushes/Terrain brush",
			.keywords = "terrain landscape ground sculpt raise lower smooth flatten hole paint brush heights",
			.needs = ACTION_NEEDS_WINDOW | editing,
			.journaled = false,
			.run = landscaping_brush,
			.arguments = {
				{ .name = "mode", .kind = argument_kind::CHOICE, .tip = "raise and lower move the ground, smooth evens it, flatten brings it to the height where the drag began, cut opens holes, fill closes them, paint lays a material down; the last one when left out", .choices = "raise lower smooth flatten cut fill paint" },
				radius,
				{ .name = "strength", .kind = argument_kind::NUMBER, .tip = "How fast it works, 0 to 1", .least = 0.0, .most = 1.0 },
				layer
			}
		},
		{
			.name = "terrain_dab",
			.title = "Shape terrain",
			.description = "Uses the terrain brush once at a place in the world. raise and lower move the middle by strength times the radius. It is one step.",
			.keywords = "terrain landscape ground sculpt raise lower smooth flatten hole paint heights",
			.needs = editing,
			.run = landscaping_dab,
			.arguments = {
				ground,
				{ .name = "mode", .kind = argument_kind::CHOICE, .tip = "What it does, as for terrain_brush", .required = true, .choices = "raise lower smooth flatten cut fill paint" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across in the world, in meters", .required = true },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Where along in the world, in meters", .required = true },
				radius,
				{ .name = "strength", .kind = argument_kind::NUMBER, .tip = "How much it does, 0 to 1", .fallback = "0.5", .least = 0.0, .most = 1.0 },
				layer
			}
		},
		{
			.name = "terrain_hills",
			.title = "Fill terrain with hills",
			.description = "Gives the whole ground new hills in place of the shape it has. Holes stay. It is one step.",
			.keywords = "terrain landscape ground hills mountains noise random generate",
			.needs = editing,
			.run = landscaping_hills,
			.arguments = {
				ground,
				{ .name = "hills", .kind = argument_kind::NUMBER, .tip = "How high the hills are, as a share of the ground's height; 0 makes it flat", .fallback = "0.5", .least = 0.0, .most = 1.0 },
				{ .name = "apart", .kind = argument_kind::NUMBER, .tip = "How far one hill is from the next, in meters", .fallback = "60", .least = 0.1, .most = 100000.0 },
				{ .name = "level", .kind = argument_kind::NUMBER, .tip = "The middle height, as a share of the ground's height", .fallback = "0.25", .least = 0.0, .most = 1.0 },
				{ .name = "seed", .kind = argument_kind::WHOLE, .tip = "Another number gives other hills", .fallback = "1", .least = 0.0, .most = 1000000.0 }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::landscaping_write ( const stock::text& path, const stock::text& text, stock::text& why ) {

	stock::text full = animation::shelf_full ( path.get ( ) );

	if ( !text.empty ( ) )
		os::folder_create ( stock::path_parent ( full ) );

	os::file_error error = text.empty ( ) ? os::file_remove ( full ) : os::file_replace ( full, text.get ( ), text.size ( ) );

	if ( error != os::file_error::NONE ) {

		why = stock::writer ( ).add ( text.empty ( ) ? "cannot remove " : "cannot write " ).add ( full ).take ( );

		return false;

	}

	play::forming_forget ( path.get ( ) );

	return true;

}

bool workshop::landscaping_find ( const world::world& in, world::entity one, landscape_place& out, stock::text& why ) {

	lathe::heights_3d rule;

	if ( !one.valid ( ) || in.types.heights_3d < 0 || !world::cells_read ( in, one, in.types.heights_3d, rule ) ) {

		why = "it has no heights_3d; terrain_make makes ground";

		return false;

	}

	out.one = one;
	out.picture = stock::text ( world::cells_text ( in, rule.picture ) );
	out.placed = play::drawing_place ( in, one );
	out.size = stock::abs ( stock::vector3 { rule.size.x, rule.size.y, rule.size.z } * out.placed.scale );

	if ( !out.picture.ends ( ".png" ) ) {

		why = out.picture.empty ( ) ? "the ground has no picture of heights yet" : "only heights kept in a .png can be shaped";

		return false;

	}

	return true;

}

bool workshop::landscaping_load ( const landscape_place& at, stock::text& before, play::sculpt_ground& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( animation::shelf_full ( at.picture.get ( ) ), bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( at.picture ).take ( );

		return false;

	}

	before = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return play::sculpting_ground_read ( bytes.data ( ), bytes.count ( ), out, why );

}

bool workshop::landscaping_paint_find ( const world::world& in, world::entity one, const stock::text& root, stock::text& path, stock::text& why ) {

	lathe::material_3d wears;
	models::material look;
	stock::list < stock::text > chain;

	if ( !world::cells_read ( in, one, in.types.material_3d, wears ) ) {

		why = "the ground has no material_3d to paint";

		return false;

	}

	if ( !models::material_inherit ( root, stock::text ( world::cells_text ( in, wears.file ) ), look, chain, why ) )
		return false;

	int32_t field = models::material_field_find ( "layers" );

	path = field < 0 ? stock::text ( ) : models::material_path ( look, models::material_fields [ field ] );

	if ( path.ends ( ".png" ) )
		return true;

	why = "the ground's material needs a .png named by its layers, which says where each layer lies";

	return false;

}

bool workshop::landscaping_paint_load ( const stock::text& path, stock::text& before, play::sculpt_paint& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( animation::shelf_full ( path.get ( ) ), bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "cannot read " ).add ( path ).take ( );

		return false;

	}

	before = stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return play::sculpting_paint_read ( bytes.data ( ), bytes.count ( ), out, why );

}

stock::vector3 workshop::landscaping_into ( const landscape_place& at, const stock::vector3d& point ) {

	return stock::rotate ( stock::conjugate ( at.placed.rotation ), stock::relative ( point, at.placed.position ) );

}

int32_t workshop::landscaping_mode ( const char* name ) {

	for ( int32_t i = 0; i < SCULPTING_MODES; i++ )
		if ( name && stock::equal ( name, landscaping_modes [ i ] ) )
			return i;

	return -1;

}

const char* workshop::landscaping_title ( play::sculpt_mode mode ) {

	const char* const titles [ SCULPTING_MODES ] = { "Raise ground", "Lower ground", "Smooth ground", "Flatten ground", "Cut holes", "Fill holes", "Paint ground" };

	return titles [ static_cast < int32_t > ( mode ) ];

}

bool workshop::landscaping_make ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path ( given.get ( "path" ) );
	float width = static_cast < float > ( rigging_number ( given, "width", 200.0 ) );
	float height = static_cast < float > ( rigging_number ( given, "height", 40.0 ) );
	float hills = static_cast < float > ( rigging_number ( given, "hills", 0.0 ) );
	int32_t points = static_cast < int32_t > ( rigging_number ( given, "points", 513.0 ) );
	stock::text files [ LANDSCAPING_LOOKS + 3 ];
	stock::text whole [ LANDSCAPING_LOOKS + 3 ];
	play::sculpt_ground ground;
	play::sculpt_paint paint;
	models::material look;
	bool fine = true;

	if ( path.size ( ) < 5 || !path.ends ( ".png" ) ) {

		out.message = stock::text ( "the picture of heights ends in .png" );

		return false;

	}

	if ( !making_inside ( path.get ( ), out.message ) )
		return false;

	stock::text stem = path.part ( 0, path.size ( ) - 4 );

	files [ 0 ] = path;
	files [ 1 ] = stock::writer ( ).add ( stem ).add ( "-layers.png" ).take ( );
	files [ 2 ] = stock::writer ( ).add ( stem ).add ( ".material" ).take ( );

	for ( int32_t i = 0; i < LANDSCAPING_LOOKS; i++ )
		files [ i + 3 ] = stock::writer ( ).add ( stem ).letter ( '-' ).add ( landscaping_looks [ i ].name ).add ( ".material" ).take ( );

	for ( const stock::text& one : files ) {

		if ( !os::file_exists ( animation::shelf_full ( one.get ( ) ) ) )
			continue;

		out.message = stock::writer ( ).add ( "there is already a " ).add ( one ).take ( );

		return false;

	}

	ground.width = points;
	ground.height = points;
	ground.heights.resize ( points * points );
	ground.clear.resize ( points * points );
	play::sculpting_hills ( ground, { width, height, width }, LANDSCAPING_LEVEL, hills, static_cast < float > ( rigging_number ( given, "apart", 60.0 ) ), static_cast < uint32_t > ( rigging_number ( given, "seed", 1.0 ) ) );
	paint.width = LANDSCAPING_PAINT;
	paint.height = LANDSCAPING_PAINT;
	paint.shares.resize ( LANDSCAPING_PAINT * LANDSCAPING_PAINT * SCULPTING_LAYERS );
	look.from = files [ 3 ];

	for ( int32_t i = 0; i < SCULPTING_LAYERS; i++ )
		look.layers [ i ] = files [ i + 4 ];

	int32_t field = models::material_field_find ( "layers" );

	if ( field >= 0 )
		models::material_path ( look, models::material_fields [ field ] ) = files [ 1 ];

	for ( int32_t i = 0; i < MATERIAL_FIELDS; i++ )
		if ( stock::text ( models::material_fields [ i ].name ).starts ( "layer" ) && !stock::equal ( models::material_fields [ i ].name, "layer_edge" ) )
			look.set |= 1ull << i;

	if ( !play::sculpting_ground_write ( ground, whole [ 0 ] ) || !play::sculpting_paint_write ( paint, whole [ 1 ] ) ) {

		out.message = stock::text ( "the pictures cannot be made" );

		return false;

	}

	whole [ 2 ] = models::material_text ( look );

	for ( int32_t i = 0; i < LANDSCAPING_LOOKS; i++ ) {

		const landscape_look& from = landscaping_looks [ i ];

		whole [ i + 3 ] = stock::writer ( ).add ( "lathe material 1\ncolor " ).real ( from.color [ 0 ] ).letter ( ' ' ).real ( from.color [ 1 ] ).letter ( ' ' ).real ( from.color [ 2 ] ).add ( " 1\nrough " ).real ( from.rough ).letter ( '\n' ).take ( );

	}

	for ( int32_t i = LANDSCAPING_LOOKS + 2; fine && i >= 0; i-- )
		fine = journal_file ( *at.doc, files [ i ].get ( ), stock::text ( ), whole [ i ], landscaping_write, "Create terrain" );

	uint64_t id = fine ? journal_create ( *at.doc ) : 0;

	auto set = [ & ] ( const char* name, const char* value ) {

		fine = fine && journal_set ( *at.doc, id, name, value );

	};

	set ( "name.value", "\"Terrain\"" );
	set ( "position.value", stock::writer ( ).add ( "0 " ).real ( height * -LANDSCAPING_LEVEL ).add ( " 0" ).get ( ) );
	set ( "heights_3d.picture", actions_quoted ( files [ 0 ].get ( ) ).get ( ) );
	set ( "heights_3d.size", stock::writer ( ).real ( width ).letter ( ' ' ).real ( height ).letter ( ' ' ).real ( width ).get ( ) );
	set ( "heights_3d.shown", "true" );
	set ( "collider_3d.shape", "8" );
	set ( "material_3d.file", actions_quoted ( files [ 2 ].get ( ) ).get ( ) );

	if ( !fine ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( "terrain_brush shapes and paints it" );

	return true;

}

bool workshop::landscaping_brush ( action_context& at, const action_values& given, action_result& out ) {

	ground_brush& brush = *at.grounds;
	world::entity one = at.selection.empty ( ) ? world::entity ( ) : journal_entity ( *at.doc, at.selection.back ( ) );
	const char* mode = given.get ( "mode" );
	const char* radius = given.get ( "radius" );
	const char* strength = given.get ( "strength" );
	const char* layer = given.get ( "layer" );
	int32_t wanted = landscaping_mode ( mode );
	landscape_place place;
	stock::text path;

	if ( wanted < 0 )
		wanted = static_cast < int32_t > ( brush.mode );

	if ( brush.held && wanted == static_cast < int32_t > ( brush.mode ) && !( radius && radius [ 0 ] ) && !( strength && strength [ 0 ] ) && !( layer && layer [ 0 ] ) ) {

		brush.held = false;
		out.message = stock::text ( "back to selecting and moving" );

		return true;

	}

	if ( !landscaping_find ( *at.doc->in, one, place, out.message ) )
		return false;

	if ( wanted == static_cast < int32_t > ( play::sculpt_mode::PAINT ) && !landscaping_paint_find ( *at.doc->in, one, browsing_root ( *at.game ), path, out.message ) )
		return false;

	brush.held = true;
	brush.mode = static_cast < play::sculpt_mode > ( wanted );

	if ( radius && radius [ 0 ] )
		brush.radius = static_cast < float > ( rigging_number ( given, "radius", brush.radius ) );

	if ( strength && strength [ 0 ] )
		brush.strength = static_cast < float > ( rigging_number ( given, "strength", brush.strength ) );

	if ( layer && layer [ 0 ] )
		brush.layer = static_cast < int32_t > ( rigging_number ( given, "layer", brush.layer ) );

	if ( at.measure )
		at.measure->held = false;

	if ( at.cells )
		at.cells->held = false;

	out.message = stock::writer ( ).add ( "holding the brush to " ).add ( landscaping_modes [ wanted ] ).add ( "; drag over the ground in the 3D scene view" ).take ( );

	return true;

}

bool workshop::landscaping_dab ( action_context& at, const action_values& given, action_result& out ) {

	world::entity one = journal_entity ( *at.doc, actions_id ( given.get ( "id" ) ) );
	landscape_place place;
	play::sculpt_touch touch;
	stock::text before;
	stock::text after;
	stock::text path;
	int32_t changed = 0;

	if ( !landscaping_find ( *at.doc->in, one, place, out.message ) )
		return false;

	stock::vector3 spot = landscaping_into ( place, { rigging_number ( given, "x", 0.0 ), place.placed.position.y, rigging_number ( given, "z", 0.0 ) } );

	touch.mode = static_cast < play::sculpt_mode > ( stock::max ( landscaping_mode ( given.get ( "mode" ) ), 0 ) );
	touch.x = spot.x;
	touch.z = spot.z;
	touch.radius = static_cast < float > ( rigging_number ( given, "radius", BRUSHES_GROUND_RADIUS ) );
	touch.share = static_cast < float > ( rigging_number ( given, "strength", 0.5 ) );
	touch.layer = static_cast < int32_t > ( rigging_number ( given, "layer", 1.0 ) );
	touch.size = place.size;

	if ( touch.mode == play::sculpt_mode::PAINT ) {

		play::sculpt_paint paint;

		if ( !landscaping_paint_find ( *at.doc->in, one, browsing_root ( *at.game ), path, out.message ) || !landscaping_paint_load ( path, before, paint, out.message ) )
			return false;

		changed = play::sculpting_brush ( paint, touch );
		play::sculpting_paint_write ( paint, after );

	} else {

		play::sculpt_ground ground;

		path = place.picture;

		if ( !landscaping_load ( place, before, ground, out.message ) )
			return false;

		touch.level = play::sculpting_height ( play::sculpting_relief ( ground ), { place.size.x, 1.0f, place.size.z }, touch.x, touch.z );
		changed = play::sculpting_dab ( ground, touch );
		play::sculpting_ground_write ( ground, after );

	}

	out.value = stock::text ( stock::writer ( ).number ( changed ).get ( ) );

	if ( changed == 0 ) {

		out.message = stock::text ( "nothing changed under the brush" );

		return true;

	}

	if ( !after.empty ( ) && journal_file ( *at.doc, path.get ( ), before, after, landscaping_write, landscaping_title ( touch.mode ) ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

bool workshop::landscaping_hills ( action_context& at, const action_values& given, action_result& out ) {

	world::entity one = journal_entity ( *at.doc, actions_id ( given.get ( "id" ) ) );
	landscape_place place;
	play::sculpt_ground ground;
	stock::text before;
	stock::text after;

	if ( !landscaping_find ( *at.doc->in, one, place, out.message ) || !landscaping_load ( place, before, ground, out.message ) )
		return false;

	play::sculpting_hills ( ground, place.size, static_cast < float > ( rigging_number ( given, "level", LANDSCAPING_LEVEL ) ), static_cast < float > ( rigging_number ( given, "hills", 0.5 ) ), static_cast < float > ( rigging_number ( given, "apart", 60.0 ) ), static_cast < uint32_t > ( rigging_number ( given, "seed", 1.0 ) ) );

	if ( play::sculpting_ground_write ( ground, after ) && journal_file ( *at.doc, place.picture.get ( ), before, after, landscaping_write, "Fill terrain with hills" ) )
		return true;

	out.message = at.doc->problem;

	return false;

}