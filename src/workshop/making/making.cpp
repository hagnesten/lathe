#include "workshop/making/making.h"
#include "workshop/filling/filling.h"
#include "workshop/journal/journal.h"
#include "workshop/browsing/browsing.h"
#include "workshop/listing/listing.h"
#include "workshop/sheets/sheets.h"
#include "models/fixtures/fixtures.h"
#include "models/loading/loading.h"
#include "models/splats/opening/opening.h"
#include "os/files/files/files.h"
#include "image/decoding/decoding.h"
#include "sdk/lathe/lathe.h"
#include "stock/memory/bytes/bytes.h"
#include "os/files/folders/folders.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/layouts/physics/physics.h"

void workshop::making_register ( action_registry& registry ) {

	const argument_row parent = { .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity to make it under, as @id; none for the top", .fallback = "none" };
	const action_row rows [ ] = {
		{
			.name = "entity_create_3d",
			.title = "Create 3D object",
			.description = "Makes a named entity ready for a 3D scene: a solid standing on the ground, a camera looking at the middle from above, a sun shining down at a slant, a sun that follows a date and an hour with the moon and stars after it, a point light hanging over the middle, a spot light aimed down at it, an area light like a softbox above it, a sky, a sky of real air that follows the sun, an upright sprite card, a light wind for materials that sway, fog, mist in one place, clouds in the sky, open water with waves, a room that is mirrored in and lights what is inside it, an upright mirror, a cable that hangs between two points under it, a decal lying on the ground, a scan of splats or points, a zone that changes how cameras inside it look, gravity of the scene's own, or a note that only the editor shows. It is selected and is one step.",
			.menu = "Entity/3D object",
			.keywords = "cube sphere plane cylinder cone capsule pill torus ring donut card leaf grass camera light sun point spot area lamp bulb torch panel softbox window sky skybox air atmosphere sunset dusk day night moon stars time hour date sprite card billboard wind breeze fog mist cloud clouds overcast weather water sea ocean lake pond river waves surround mirror reflection probe room bounce interior cable line wire pipe hose tube decal mark stain poster scan splat gaussian point cloud lidar zone volume post look gravity physics settings note comment remark mesh solid primitive add new",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = making_object,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What to make: a solid, a 3D camera, a sun (light), a sun with a date and an hour (day), a point light, a spot light, an area light, a sky, a sky of real air (open_air), a sprite card, the wind, fog, mist in one place, clouds, open water with waves (water), a room that lights and mirrors (surround), a flat mirror, a cable, a decal, a scan (Gaussian splats or points, from a file picked afterwards), a zone of its own look, the scene's own gravity or a note for the people who make the game", .required = true, .choices = "cube sphere plane cylinder cone capsule torus card camera light day point_light spot_light area_light sky open_air sprite wind fog mist clouds water surround mirror cable decal scan zone gravity note" },
				parent
			}
		},
		{
			.name = "entity_create_model",
			.title = "Create from model",
			.description = "Makes an entity named after a model file that draws the model where it stands, its parts in their materials' colors, with the file's cameras and lights as entities under it. A scan becomes an entity that draws its splats or points. It is selected and is one step.",
			.keywords = "model mesh gltf glb obj fbx import place add scan splat point cloud",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = making_model,
			.arguments = { { .name = "path", .tip = "A .gltf, .glb, .fbx, .obj, .dae, .3ds, .dxf, .step, .stp, .ifc, .iges, .igs, .stl, .ply, .abc, .vdb, .usd, .usda, .usdc, .usdz, .blend, .kiln, .spz, .sog, .las, .xyz or .pts file in the game's folder, relative to it", .required = true }, parent }
		},
		{
			.name = "entity_create_sprite",
			.title = "Create sprite from picture",
			.description = "Makes an entity named after a picture file that shows it as an upright card in the 3D scene, one meter high, lit and casting its shape as a shadow. It is selected and is one step.",
			.keywords = "sprite picture png card billboard flat place add",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = making_sprite,
			.arguments = { { .name = "path", .tip = "A picture in the game's folder, relative to it", .required = true }, parent }
		},
		{
			.name = "entity_create_2d",
			.title = "Create 2D object",
			.description = "Makes a named entity for a 2D scene where asked: a box or a circle shape, a sprite, a tile map sixteen tiles square, a warm point light, a spot light shining down, an area light, a sun, a dim global light, a flood light that spreads what glows, a 2D camera, a room sixteen by nine units that holds the view of a camera whose target is inside it, or an empty field of falling grains. It is selected and is one step.",
			.menu = "Entity/2D object",
			.keywords = "box circle shape sprite picture tile tilemap map light lamp spot area sun global ambient flood glow bounce camera room limits bounds grain sand water falling 2d flat add new",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = making_flat,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What to make: a box or circle shape, a sprite, a tile map, a point, spot, area, sun or global light, a flood light that spreads what glows, a 2D camera, a room that holds the view, falling grains or a note for the people who make the game", .required = true, .choices = "box circle sprite tile_map light spot_light area_light sun global_light flood_light camera room grains note" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
				{ .name = "picture", .tip = "For a sprite or a tile map, a picture in the game's folder, relative to it" },
				parent
			}
		}
	};

	actions_rows ( registry, rows );

}

workshop::making_starter workshop::making_flat_starter ( const char* kind ) {

	const making_starter starters [ ] = {
		{ "box", "\"Box\"", { { "shape_2d.kind", "0" }, { "shape_2d.color", "0.82 0.82 0.84 1" } } },
		{ "circle", "\"Circle\"", { { "shape_2d.kind", "1" }, { "shape_2d.color", "0.82 0.82 0.84 1" } } },
		{ "sprite", "\"Sprite\"", { { "sprite_2d.color", "1 1 1 1" } }, "sprite_2d.picture" },
		{ "tile_map", "\"Tile map\"", { { "tile_map_2d.joined", "true" } }, "tile_map_2d.picture" },
		{ "light", "\"Light\"", { { "light_2d.kind", "0" } } },
		{ "spot_light", "\"Spot light\"", { { "rotation.value", "0 0 -0.7071068 0.7071068" }, { "light_2d.kind", "2" }, { "light_2d.radius", "6" }, { "light_2d.shadows", "true" } } },
		{ "area_light", "\"Area light\"", { { "light_2d.kind", "3" }, { "light_2d.radius", "3" } } },
		{ "sun", "\"Sun\"", { { "rotation.value", "0 0 -0.5 0.8660254" }, { "light_2d.kind", "4" }, { "light_2d.color", "1 0.95 0.86 1" }, { "light_2d.shadows", "true" } } },
		{ "global_light", "\"Global light\"", { { "light_2d.kind", "1" }, { "light_2d.color", "0.4 0.42 0.5 1" } } },
		{ "flood_light", "\"Flood light\"", { { "flood_2d.strength", "1" } } },
		{ "grains", "\"Grains\"", { { "grains_2d.width", "256" } } },
		{ "camera", "\"Camera\"", { { "camera_2d.height", "10" } } },
		{ "room", "\"Room\"", { { "scale.value", "16 9 1" }, { "room_2d.ease", "0.5" } }, nullptr, "-100" },
		{ "note", "\"Note\"", { { "scene_note.words", "\"Note\"" } } }
	};

	for ( const making_starter& one : starters )
		if ( stock::equal ( kind, one.kind ) )
			return one;

	return making_starter ( );

}

workshop::making_starter workshop::making_solid_starter ( const char* kind ) {

	const making_starter starters [ ] = {
		{ "cube", "\"Cube\"", { { "position.value", "0 0.5 0" }, { "mesh_3d.shape", "0" }, { "mesh_3d.color", "0.82 0.82 0.84 1" } } },
		{ "sphere", "\"Sphere\"", { { "position.value", "0 0.5 0" }, { "mesh_3d.shape", "1" }, { "mesh_3d.color", "0.82 0.82 0.84 1" } } },
		{ "plane", "\"Plane\"", { { "position.value", "0 0 0" }, { "mesh_3d.shape", "2" }, { "mesh_3d.color", "0.45 0.47 0.5 1" }, { "scale.value", "10 1 10" } } },
		{ "cylinder", "\"Cylinder\"", { { "position.value", "0 0.5 0" }, { "mesh_3d.shape", "3" }, { "mesh_3d.color", "0.82 0.82 0.84 1" } } },
		{ "cone", "\"Cone\"", { { "position.value", "0 0.5 0" }, { "mesh_3d.shape", "4" }, { "mesh_3d.color", "0.82 0.82 0.84 1" } } },
		{ "capsule", "\"Capsule\"", { { "position.value", "0 0.5 0" }, { "mesh_3d.shape", "5" }, { "mesh_3d.color", "0.82 0.82 0.84 1" } } },
		{ "torus", "\"Torus\"", { { "position.value", "0 0.125 0" }, { "mesh_3d.shape", "6" }, { "mesh_3d.color", "0.82 0.82 0.84 1" } } },
		{ "card", "\"Card\"", { { "position.value", "0 0.5 0" }, { "mesh_3d.shape", "7" }, { "mesh_3d.color", "0.82 0.82 0.84 1" } } },
		{ "camera", "\"Camera\"", { { "position.value", "0 3 8" }, { "rotation.value", "-0.17 0 0 0.985" }, { "camera_3d.field_y", "60" } } },
		{ "light", "\"Sun\"", { { "position.value", "0 6 0" }, { "rotation.value", "-0.4215 0.2223 0.1074 0.8721" }, { "light_3d.kind", "0" } } },
		{ "point_light", "\"Point light\"", { { "position.value", "0 2.5 0" }, { "light_3d.kind", "1" }, { "light_3d.color", "1 0.86 0.66 1" }, { "light_3d.intensity", "1.5" }, { "light_3d.range", "8" } } },
		{
			"spot_light",
			"\"Spot light\"",
			{
				{ "position.value", "0 4 3" },
				{ "rotation.value", "-0.5 0 0 0.866" },
				{ "light_3d.kind", "2" },
				{ "light_3d.color", "1 1 1 1" },
				{ "light_3d.intensity", "2" },
				{ "light_3d.range", "12" },
				{ "light_3d.cone", "50" },
				{ "light_3d.inner", "35" }
			}
		},
		{
			"area_light",
			"\"Area light\"",
			{
				{ "position.value", "0 3 0" },
				{ "rotation.value", "-0.7071068 0 0 0.7071068" },
				{ "light_3d.kind", "3" },
				{ "light_3d.color", "1 1 1 1" },
				{ "light_3d.intensity", "6" },
				{ "light_3d.range", "12" },
				{ "light_3d.size", "2 1" }
			}
		},
		{ "sky", "\"Sky\"", { { "sky_3d.intensity", "1" } } },
		{ "sprite", "\"Sprite\"", { { "position.value", "0 0 0" }, { "sprite_3d.facing", "2" }, { "sprite_3d.color", "0.82 0.82 0.84 1" } } },
		{ "wind", "\"Wind\"", { { "position.value", "0 2 0" }, { "wind_3d.strength", "1" } } },
		{ "fog", "\"Fog\"", { { "position.value", "0 0 0" }, { "fog_3d.density", "0.02" } } },
		{ "mist", "\"Mist\"", { { "position.value", "0 1 0" }, { "mist_3d.density", "0.3" } } },
		{ "clouds", "\"Clouds\"", { { "position.value", "0 0 0" }, { "cloud_3d.cover", "0.5" } } },
		{ "water", "\"Water\"", { { "position.value", "0 0 0" }, { "water_3d.height", "0.6" } } },
		{ "surround", "\"Surround\"", { { "position.value", "0 2 0" }, { "surround_3d.size", "10 4 10" } } },
		{
			"mirror",
			"\"Mirror\"",
			{
				{ "position.value", "0 1 0" },
				{ "rotation.value", "0 1 0 0" },
				{ "scale.value", "1 2 1" },
				{ "mesh_3d.shape", "7" },
				{ "mesh_3d.color", "0.95 0.95 0.95 1" },
				{ "mesh_3d.metal", "1" },
				{ "mesh_3d.rough", "0" },
				{ "flat_mirror_3d.strength", "1" }
			}
		},
		{ "cable", "\"Cable\"", { { "position.value", "0 2 0" }, { "line_3d.color", "0.16 0.16 0.17 1" }, { "line_3d.sag", "0.4" } } },
		{ "decal", "\"Decal\"", { { "position.value", "0 0 0" }, { "rotation.value", "-0.7071068 0 0 0.7071068" }, { "decal_3d.color", "0.25 0.26 0.28 1" } } },
		{ "scan", "\"Scan\"", { { "position.value", "0 0 0" }, { "splats_3d.size", "1" } } },
		{ "day", "\"Day and night\"", { { "position.value", "0 6 0" }, { "light_3d.kind", "0" }, { "day_3d.hour", "9" } } },
		{ "open_air", "\"Open air\"", { { "sky_3d.light", "1" }, { "sky_3d.sun_size", "0.53" }, { "atmosphere_3d.haze", "1" } } },
		{ "zone", "\"Zone\"", { { "position.value", "0 2 0" }, { "zone_3d.shape", "0" }, { "grading_3d.temperature", "8000" } } },
		{ "gravity", "\"Gravity\"", { { "scene_physics.gravity", "0 -9.81 0" } } },
		{ "note", "\"Note\"", { { "position.value", "0 1 0" }, { "scene_note.words", "\"Note\"" } } }
	};

	for ( const making_starter& one : starters )
		if ( stock::equal ( kind, one.kind ) )
			return one;

	return making_starter ( );

}

bool workshop::making_fields ( action_context& at, const making_starter& from, uint64_t id ) {

	for ( const making_field& field : from.fields )
		if ( field.path && !journal_set ( *at.doc, id, field.path, field.value ) )
			return false;

	return true;

}

bool workshop::making_airy ( const char* kind ) {

	const char* airy [ ] = { "day", "sky", "open_air", "wind", "fog", "mist", "clouds", "water" };

	for ( const char* one : airy )
		if ( stock::equal ( kind, one ) )
			return true;

	return false;

}

bool workshop::making_flat ( action_context& at, const action_values& given, action_result& out ) {

	making_starter from = making_flat_starter ( given.get ( "kind" ) );
	uint64_t parent = actions_id ( given.get ( "parent" ) );
	const char* x = given.get ( "x" );
	const char* y = given.get ( "y" );
	const char* path = given.get ( "picture" );
	stock::text picture;

	if ( path && path [ 0 ] ) {

		if ( !at.game ) {

			out.message = stock::text ( "a picture needs an open project, so it can be found in the game's folder" );

			return false;

		}

		stock::text root = browsing_root ( *at.game );

		if ( !making_relative ( root, stock::text ( path ), picture ) ) {

			out.message = stock::text ( stock::writer ( ).add ( "the picture must be a file inside the game's folder, " ).add ( root ).get ( ) );

			return false;

		}

	}

	uint64_t id = journal_create ( *at.doc );
	stock::writer place;

	place.add ( x && x [ 0 ] ? x : "0" ).letter ( ' ' ).add ( y && y [ 0 ] ? y : "0" ).letter ( ' ' ).add ( from.depth );

	bool fine = entity_filler ( *at.doc, id ).set ( "name.value", from.title ).set ( "position.value", place.get ( ) ).fine && making_fields ( at, from, id );

	if ( fine && from.picture && !picture.empty ( ) )
		fine = entity_filler ( *at.doc, id ).text ( from.picture, picture ).fine;

	if ( fine && parent )
		fine = journal_move ( *at.doc, id, parent, 0 );

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "created a " ).add ( given.get ( "kind" ) ).get ( ) );

	return true;

}

bool workshop::making_sprite ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	uint64_t parent = actions_id ( given.get ( "parent" ) );
	stock::text root = browsing_root ( *at.game );
	stock::text relative;
	stock::list < uint8_t > bytes;
	stock::list < image::decoding_file > beside;
	image::picture read;

	if ( !path || !making_relative ( root, stock::text ( path ), relative ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the picture must be a file inside the game's folder, " ).add ( root ).get ( ) );

		return false;

	}

	stock::text file;
	stock::text part;
	stock::text why;

	image::decoding_split ( relative, file, part );

	bool readable = sheets_beside ( stock::path_join ( root, file ), part, beside, why ) && os::file_load ( stock::path_join ( root, file ), bytes ) == os::file_error::NONE && image::decoding_read ( bytes.data ( ), bytes.count ( ), part.get ( ), read, why, &beside );

	if ( !readable || read.height <= 0 ) {

		out.message = stock::text ( stock::writer ( ).add ( "the picture cannot be read: " ).add ( relative ).get ( ) );

		return false;

	}

	uint64_t id = journal_create ( *at.doc );
	entity_filler made ( *at.doc, id );
	stock::writer size;

	size.fixed ( static_cast < double > ( read.width ) / static_cast < double > ( read.height ), 3 ).add ( " 1" );
	made.text ( "name.value", stock::path_stem ( relative ) ).set ( "position.value", "0 0 0" );
	made.text ( "sprite_3d.picture", relative ).set ( "sprite_3d.size", size.get ( ) ).set ( "sprite_3d.facing", "2" );

	bool fine = made.fine;

	if ( fine && parent )
		fine = journal_move ( *at.doc, id, parent, 0 );

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "made " ).add ( stock::path_stem ( relative ) ).add ( " from " ).add ( relative ).add ( ", " ).number ( read.width ).letter ( 'x' ).number ( read.height ).get ( ) );

	return true;

}

bool workshop::making_inside ( const char* path, stock::text& why ) {

	stock::text plain = stock::path_normalize ( stock::text ( path ) );

	if ( !stock::path_is_absolute ( plain ) && !( plain == ".." ) && !plain.starts ( "../" ) && plain.find ( "\\" ) < 0 )
		return true;

	why = stock::writer ( ).add ( path ).add ( " is outside the game's folder" ).take ( );

	return false;

}

bool workshop::making_relative ( const stock::text& root, const stock::text& path, stock::text& out ) {

	stock::text base = stock::path_normalize ( root );
	stock::text full = stock::path_normalize ( stock::path_is_absolute ( path ) ? path : stock::path_join ( root, path ) );

	if ( full.size ( ) <= base.size ( ) + 1 || !stock::path_holds ( base, full ) )
		return false;

	out = full.part ( base.size ( ) + 1, full.size ( ) - base.size ( ) - 1 );

	for ( int32_t i = 0; i < out.size ( ); i++ )
		if ( out [ i ] == '\\' )
			return false;

	return true;

}

bool workshop::making_file ( action_context& at, const char* path, const char* ending, const char* letters, stock::text& relative, stock::text& full, action_result& out ) {

	stock::text root = browsing_root ( *at.game );

	if ( !making_relative ( root, stock::text ( path ), relative ) || !relative.ends ( ending ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the path must end in " ).add ( ending ).add ( " and be inside the game's folder, " ).add ( root ).get ( ) );

		return false;

	}

	full = stock::path_normalize ( stock::path_join ( root, relative ) );

	if ( os::file_exists ( full ) ) {

		out.message = stock::text ( stock::writer ( ).add ( relative ).add ( " exists already; choose it in the inspector instead" ).get ( ) );

		return false;

	}

	if ( !os::folder_ready ( stock::path_parent ( full ) ) || os::file_replace ( full, letters, stock::length ( letters ) ) != os::file_error::NONE ) {

		out.message = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( full ).get ( ) );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "wrote " ).add ( relative ).get ( ) );

	return true;

}

bool workshop::making_model ( action_context& at, const action_values& given, action_result& out ) {

	const char* path = given.get ( "path" );
	uint64_t parent = actions_id ( given.get ( "parent" ) );
	stock::text root = browsing_root ( *at.game );
	stock::text relative;
	models::model shape;
	stock::text why;

	if ( !path || !making_relative ( root, stock::text ( path ), relative ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the model must be a file inside the game's folder, " ).add ( root ).get ( ) );

		return false;

	}

	if ( models::splats_is ( stock::path_join ( root, relative ) ) )
		return making_scan ( at, root, relative, parent, out );

	if ( !models::model_load ( stock::path_join ( root, relative ), shape, why ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the model cannot be read: " ).add ( why ).get ( ) );

		return false;

	}

	uint64_t id = journal_create ( *at.doc );
	int32_t cameras = shape.cameras.count ( );
	int32_t lamps = shape.lamps.count ( );
	stock::writer said;
	bool fine = entity_filler ( *at.doc, id ).text ( "name.value", stock::path_stem ( relative ) ).set ( "position.value", "0 0 0" ).text ( "model_3d.path", relative ).fine;

	if ( fine && parent )
		fine = journal_move ( *at.doc, id, parent, 0 );

	for ( int32_t i = 0; fine && i < cameras; i++ )
		fine = making_camera ( at, shape, shape.cameras [ i ], id );

	for ( int32_t i = 0; fine && i < lamps; i++ )
		fine = making_lamp ( at, shape, shape.lamps [ i ], id );

	if ( !fine )
		return false;

	said.add ( "made " ).add ( stock::path_stem ( relative ) ).add ( " from " ).add ( relative ).add ( ", " ).number ( shape.vertices.count ( ) ).add ( " points in " ).number ( shape.parts.count ( ) ).add ( shape.parts.count ( ) == 1 ? " part" : " parts" );

	if ( cameras > 0 )
		said.add ( ", " ).number ( cameras ).add ( cameras == 1 ? " camera" : " cameras" );

	if ( lamps > 0 )
		said.add ( ", " ).number ( lamps ).add ( lamps == 1 ? " light" : " lights" );

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = said.take ( );

	return true;

}

bool workshop::making_scan ( action_context& at, const stock::text& root, const stock::text& relative, uint64_t parent, action_result& out ) {

	models::splat_cloud cloud;
	stock::text why;

	if ( !models::splats_load ( stock::path_join ( root, relative ), cloud, why ) ) {

		out.message = stock::writer ( ).add ( "the scan cannot be read: " ).add ( why ).take ( );

		return false;

	}

	uint64_t id = journal_create ( *at.doc );
	bool fine = entity_filler ( *at.doc, id ).text ( "name.value", stock::path_stem ( relative ) ).set ( "position.value", "0 0 0" ).text ( "splats_3d.file", relative ).fine;

	if ( fine && parent )
		fine = journal_move ( *at.doc, id, parent, 0 );

	if ( !fine )
		return false;

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::writer ( ).add ( "made " ).add ( stock::path_stem ( relative ) ).add ( " from " ).add ( relative ).add ( ", " ).add ( models::cloud_words ( cloud ) ).take ( );

	return true;

}

uint64_t workshop::making_fixture ( action_context& at, const models::model& shape, int32_t node, stock::vector3 ahead, stock::vector3 up, const char* fallback, uint64_t parent ) {

	stock::transform placed;

	if ( !models::fixture_place ( shape, node, ahead, up, placed ) )
		return 0;

	uint64_t id = journal_create ( *at.doc );
	stock::text name = shape.nodes [ node ].name;
	stock::writer turned;
	entity_filler made ( *at.doc, id );

	turned.real ( placed.rotation.x ).letter ( ' ' ).real ( placed.rotation.y ).letter ( ' ' ).real ( placed.rotation.z ).letter ( ' ' ).real ( placed.rotation.w );
	made.text ( "name.value", name.empty ( ) ? stock::text ( fallback ) : name ).place ( "position.value", placed.position ).set ( "rotation.value", turned.get ( ) ).under ( parent, 0 );

	return made.fine ? id : 0;

}

bool workshop::making_camera ( action_context& at, const models::model& shape, const models::model_camera& camera, uint64_t parent ) {

	uint64_t id = making_fixture ( at, shape, camera.node, camera.ahead, camera.up, "Camera", parent );

	stock::text shift = stock::writer ( ).real ( camera.shift [ 0 ] ).letter ( ' ' ).real ( camera.shift [ 1 ] ).take ( );

	return id && entity_filler ( *at.doc, id ).real ( "camera_3d.field_y", camera.field ).real ( "camera_3d.near", camera.near ).real ( "camera_3d.far", camera.far ).set ( "camera_3d.shift", shift.get ( ) ).fine;

}

bool workshop::making_lamp ( action_context& at, const models::model& shape, const models::model_lamp& lamp, uint64_t parent ) {

	uint64_t id = making_fixture ( at, shape, lamp.node, lamp.ahead, lamp.up, "Light", parent );
	stock::writer color;
	bool sun = lamp.kind == models::lamp_kind::SUN;
	bool spot = lamp.kind == models::lamp_kind::SPOT;

	if ( !id )
		return false;

	entity_filler made ( *at.doc, id );

	color.real ( lamp.color [ 0 ] ).letter ( ' ' ).real ( lamp.color [ 1 ] ).letter ( ' ' ).real ( lamp.color [ 2 ] ).add ( " 1" );
	made.set ( "light_3d.kind", sun ? "0" : spot ? "2" : "1" ).set ( "light_3d.color", color.get ( ) ).real ( "light_3d.intensity", lamp.strength );

	if ( !sun )
		made.real ( "light_3d.range", lamp.range );

	if ( spot )
		made.real ( "light_3d.cone", lamp.cone ).real ( "light_3d.inner", lamp.inner );

	return made.fine;

}

bool workshop::making_cable ( action_context& at, uint64_t id ) {

	const char* names [ 2 ] = { "\"Start\"", "\"End\"" };
	const char* places [ 2 ] = { "-2 0 0", "2 0 0" };

	for ( int32_t i = 0; i < 2; i++ ) {

		uint64_t point = journal_create ( *at.doc );

		if ( !journal_move ( *at.doc, point, id, i ) || !entity_filler ( *at.doc, point ).set ( "name.value", names [ i ] ).set ( "position.value", places [ i ] ).fine )
			return false;

	}

	return true;

}

bool workshop::making_object ( action_context& at, const action_values& given, action_result& out ) {

	making_starter from = making_solid_starter ( given.get ( "kind" ) );
	uint64_t parent = actions_id ( given.get ( "parent" ) );

	uint64_t id = journal_create ( *at.doc );
	bool fine = journal_set ( *at.doc, id, "name.value", from.title ) && making_fields ( at, from, id );

	if ( fine && stock::equal ( from.kind, "cable" ) )
		fine = making_cable ( at, id );

	if ( fine && parent )
		fine = journal_move ( *at.doc, id, parent, 0 );

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "created a " ).add ( given.get ( "kind" ) ).get ( ) );

	return true;

}