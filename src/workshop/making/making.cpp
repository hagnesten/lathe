#include "workshop/making/making.h"
#include "workshop/filling/filling.h"
#include "workshop/journal/journal.h"
#include "workshop/browsing/browsing.h"
#include "workshop/listing/listing.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "image/decoding/decoding.h"
#include "sdk/lathe/lathe.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/layouts/physics/physics.h"

void workshop::making_register ( action_registry& registry ) {

	stock::writer kinds;

	for ( const char* kind : world::rows_words < lathe::body_kind > )
		kinds.add ( kinds.size ( ) > 0 ? " " : "" ).add ( kind );

	const argument_row parent = { .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity to make it under, as @id; none for the top", .fallback = "none" };
	const action_row rows [ ] = {
		{
			.name = "entity_create_3d",
			.title = "Create 3D object",
			.description = "Makes a named entity ready for a 3D scene: a solid standing on the ground, a camera looking at the middle from above, a sun shining down at a slant, a point light hanging over the middle, a spot light aimed down at it, an area light like a softbox above it, a sky, an upright sprite card, or a light wind for materials that sway. It is selected and is one step.",
			.menu = "Entity/3D object",
			.keywords = "cube sphere plane cylinder cone capsule pill torus ring donut card leaf grass camera light sun point spot area lamp bulb torch panel softbox window sky skybox sprite card billboard wind breeze mesh solid primitive add new",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = making_object,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What to make: a solid, a 3D camera, a sun (light), a point light, a spot light, an area light, a sky, a sprite card or the wind", .required = true, .choices = "cube sphere plane cylinder cone capsule torus card camera light point_light spot_light area_light sky sprite wind" },
				parent
			}
		},
		{
			.name = "entity_create_model",
			.title = "Create from model",
			.description = "Makes an entity named after a model file that draws the model where it stands, its parts in their materials' colors. It is selected and is one step.",
			.keywords = "model mesh gltf glb obj fbx import place add",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = making_model,
			.arguments = { { .name = "path", .tip = "A .gltf, .glb, .obj or .fbx file in the game's folder, relative to it", .required = true }, parent }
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
			.name = "body_add",
			.title = "Add physics body",
			.description = "Gives an entity a rigid body and a collider fitted to what it shows: a box for a cube, a ball for a sphere, a cylinder, cone or capsule for those, a flat cylinder for a torus, a thin box for a card, a thin static box for a plane, and a box or a circle for a 2D shape. It is one step.",
			.menu = "Entity/Physics body",
			.keywords = "physics rigid body collider collision gravity fall dynamic static kinematic",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = making_body,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to give a body, as @id", .required = true },
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "How the body moves: dynamic falls and is pushed, kinematic moves only at its own velocity, static never moves", .fallback = "dynamic", .choices = kinds.get ( ) }
			}
		},
		{
			.name = "entity_create_2d",
			.title = "Create 2D object",
			.description = "Makes a named entity for a 2D scene where asked: a box or a circle shape, a sprite, a tile map sixteen tiles square, a warm point light, a dim global light or a 2D camera. It is selected and is one step.",
			.menu = "Entity/2D object",
			.keywords = "box circle shape sprite picture tile tilemap map light lamp global ambient camera 2d flat add new",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = making_flat,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What to make: a box or circle shape, a sprite, a tile map, a point light, a global light or a 2D camera", .required = true, .choices = "box circle sprite tile_map light global_light camera" },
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
		{ "tile_map", "\"Tile map\"", { { "tile_map_2d.width", "16" } }, "tile_map_2d.picture" },
		{ "light", "\"Light\"", { { "light_2d.kind", "0" } } },
		{ "global_light", "\"Global light\"", { { "light_2d.kind", "1" }, { "light_2d.color", "0.4 0.42 0.5 1" } } },
		{ "camera", "\"Camera\"", { { "camera_2d.height", "10" } } }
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
		{ "wind", "\"Wind\"", { { "position.value", "0 2 0" }, { "wind_3d.strength", "1" } } }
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

	place.add ( x && x [ 0 ] ? x : "0" ).letter ( ' ' ).add ( y && y [ 0 ] ? y : "0" ).add ( " 0" );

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
	image::picture read;

	if ( !path || !making_relative ( root, stock::text ( path ), relative ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the picture must be a file inside the game's folder, " ).add ( root ).get ( ) );

		return false;

	}

	stock::text file;
	stock::text part;
	stock::text why;

	image::decoding_split ( relative, file, part );

	bool readable = os::file_load ( stock::path_join ( root, file ), bytes ) == os::file_error::NONE && image::decoding_read ( bytes.data ( ), bytes.count ( ), part.get ( ), read, why );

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

bool workshop::making_body ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* asked = given.get ( "kind" );
	constexpr world::row_words kinds = world::rows_names < lathe::body_kind > ( );
	uint32_t kind = lathe::BODY_DYNAMIC;

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	for ( int32_t i = 0; i < kinds.count; i++ )
		if ( asked && stock::equal ( asked, kinds.words [ i ] ) )
			kind = static_cast < uint32_t > ( i );

	const world::world& in = *at.doc->in;
	bool flat = ( in.types.shape_2d >= 0 && world::world_has ( in, one, in.types.shape_2d ) ) || ( in.types.position_2d >= 0 && world::world_has ( in, one, in.types.position_2d ) );

	if ( flat ? !making_body_flat ( at, id, kind, out ) : !making_body_solid ( at, id, kind, out ) )
		return false;

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );

	return true;

}

bool workshop::making_body_flat ( action_context& at, uint64_t id, uint32_t kind, action_result& out ) {

	const world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, id );
	uint32_t look = lathe::SHAPE_2D_BOX;

	if ( in.types.shape_2d >= 0 && world::world_has ( in, one, in.types.shape_2d ) )
		stock::bytes_copy ( &look, world::world_read ( in, one, in.types.shape_2d ), 4 );

	bool round = look == lathe::SHAPE_2D_CIRCLE;
	entity_filler body ( *at.doc, id );

	body.number ( "rigid_body_2d.kind", kind ).number ( "collider_2d.shape", round ? lathe::COLLIDER_2D_CIRCLE : lathe::COLLIDER_2D_BOX );
	out.message = stock::writer ( ).add ( "gave it a " ).add ( world::rows_words < lathe::body_kind > [ kind ] ).add ( " 2D body with a " ).add ( round ? "circle" : "box" ).add ( " collider" ).take ( );

	return body.fine;

}

bool workshop::making_body_solid ( action_context& at, uint64_t id, uint32_t kind, action_result& out ) {

	const making_collider colliders [ ] = {
		{ lathe::COLLIDER_BOX, "box" },
		{ lathe::COLLIDER_SPHERE, "ball" },
		{ lathe::COLLIDER_BOX, "thin box" },
		{ lathe::COLLIDER_CYLINDER, "cylinder" },
		{ lathe::COLLIDER_CONE, "cone" },
		{ lathe::COLLIDER_CAPSULE, "capsule" },
		{ lathe::COLLIDER_CYLINDER, "flat cylinder" },
		{ lathe::COLLIDER_BOX, "thin box" }
	};

	const world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, id );
	uint32_t look = lathe::MESH_3D_CUBE;

	if ( in.types.mesh_3d >= 0 && world::world_has ( in, one, in.types.mesh_3d ) )
		stock::bytes_copy ( &look, world::world_read ( in, one, in.types.mesh_3d ), 4 );

	if ( look > lathe::MESH_3D_CARD )
		look = lathe::MESH_3D_CUBE;

	bool plane = look == lathe::MESH_3D_PLANE;
	uint32_t moves = plane ? lathe::BODY_STATIC : kind;
	entity_filler body ( *at.doc, id );

	body.number ( "rigid_body_3d.kind", moves ).number ( "collider_3d.shape", colliders [ look ].shape );

	if ( plane )
		body.set ( "collider_3d.size", "1 0.02 1" ).set ( "collider_3d.center", "0 -0.01 0" );
	else if ( look == lathe::MESH_3D_CAPSULE )
		body.set ( "collider_3d.radius", "0.25" );
	else if ( look == lathe::MESH_3D_TORUS )
		body.set ( "collider_3d.height", "0.25" );
	else if ( look == lathe::MESH_3D_CARD )
		body.set ( "collider_3d.size", "1 1 0.02" );

	out.message = stock::writer ( ).add ( "gave it a " ).add ( world::rows_words < lathe::body_kind > [ moves ] ).add ( " body with a " ).add ( colliders [ look ].name ).add ( " collider" ).take ( );

	return body.fine;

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

	if ( !models::model_load ( stock::path_join ( root, relative ), shape, why ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the model cannot be read: " ).add ( why ).get ( ) );

		return false;

	}

	uint64_t id = journal_create ( *at.doc );
	bool fine = entity_filler ( *at.doc, id ).text ( "name.value", stock::path_stem ( relative ) ).set ( "position.value", "0 0 0" ).text ( "model_3d.path", relative ).fine;

	if ( fine && parent )
		fine = journal_move ( *at.doc, id, parent, 0 );

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "made " ).add ( stock::path_stem ( relative ) ).add ( " from " ).add ( relative ).add ( ", " ).number ( shape.vertices.count ( ) ).add ( " points in " ).number ( shape.parts.count ( ) ).add ( shape.parts.count ( ) == 1 ? " part" : " parts" ).get ( ) );

	return true;

}

bool workshop::making_object ( action_context& at, const action_values& given, action_result& out ) {

	making_starter from = making_solid_starter ( given.get ( "kind" ) );
	uint64_t parent = actions_id ( given.get ( "parent" ) );

	uint64_t id = journal_create ( *at.doc );
	bool fine = journal_set ( *at.doc, id, "name.value", from.title ) && making_fields ( at, from, id );

	if ( fine && parent )
		fine = journal_move ( *at.doc, id, parent, 0 );

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "created a " ).add ( given.get ( "kind" ) ).get ( ) );

	return true;

}