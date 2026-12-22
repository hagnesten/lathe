#include "workshop/making/making.h"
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

void workshop::making_register ( action_registry& registry ) {

	const char* kinds [ MAKING_KINDS ] = { "cube", "sphere", "plane", "cylinder", "cone", "camera", "light", "point_light", "spot_light", "area_light", "sky", "sprite" };
	stock::list < action_argument > made_of;
	action_argument kind = actions_argument ( "kind", argument_kind::CHOICE, "What to make: a solid, a 3D camera, a sun (light), a point light, a spot light, an area light, a sky or a sprite card", true, nullptr );
	action_definition made;
	stock::text why;

	for ( const char* one : kinds )
		kind.choices.push ( stock::text ( one ) );

	made_of.push ( kind );
	made_of.push ( actions_argument ( "parent", argument_kind::ENTITY, "The entity to make it under, as @id; none for the top", false, "none" ) );
	made.name = stock::text ( "entity_create_3d" );
	made.title = stock::text ( "Create 3D object" );
	made.description = stock::text ( "Makes a named entity ready for a 3D scene: a solid standing on the ground, a camera looking at the middle from above, a sun shining down at a slant, a point light hanging over the middle, a spot light aimed down at it, an area light like a softbox above it, a sky, or an upright sprite card. It is selected and is one step." );
	made.menu = stock::text ( "Entity/3D object" );
	made.keywords = stock::text ( "cube sphere plane cylinder cone camera light sun point spot area lamp bulb torch panel softbox window sky skybox sprite card billboard mesh solid primitive add new" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.journaled = true;
	made.arguments = made_of;
	made.run = making_object;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "A .gltf, .glb, .obj or .fbx file in the game's folder, relative to it", true, nullptr ) );
	made.arguments.push ( actions_argument ( "parent", argument_kind::ENTITY, "The entity to make it under, as @id; none for the top", false, "none" ) );
	made.name = stock::text ( "entity_create_model" );
	made.title = stock::text ( "Create from model" );
	made.description = stock::text ( "Makes an entity named after a model file that draws the model where it stands, its parts in their materials' colors. It is selected and is one step." );
	made.menu = stock::text ( );
	made.keywords = stock::text ( "model mesh gltf glb obj fbx import place add" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT;
	made.run = making_model;
	actions_register ( registry, made, why );

	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "path", argument_kind::TEXT, "A picture in the game's folder, relative to it", true, nullptr ) );
	made.arguments.push ( actions_argument ( "parent", argument_kind::ENTITY, "The entity to make it under, as @id; none for the top", false, "none" ) );
	made.name = stock::text ( "entity_create_sprite" );
	made.title = stock::text ( "Create sprite from picture" );
	made.description = stock::text ( "Makes an entity named after a picture file that shows it as an upright card in the 3D scene, one meter high, lit and casting its shape as a shadow. It is selected and is one step." );
	made.keywords = stock::text ( "sprite picture png card billboard flat place add" );
	made.run = making_sprite;
	actions_register ( registry, made, why );

	action_argument kind_of_body = actions_argument ( "kind", argument_kind::CHOICE, "How the body moves: dynamic falls and is pushed, kinematic moves only at its own velocity, static never moves", false, "dynamic" );

	kind_of_body.choices.push ( stock::text ( "dynamic" ) );
	kind_of_body.choices.push ( stock::text ( "kinematic" ) );
	kind_of_body.choices.push ( stock::text ( "static" ) );
	made.arguments.clear ( );
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity to give a body, as @id", true, nullptr ) );
	made.arguments.push ( kind_of_body );
	made.name = stock::text ( "body_add" );
	made.title = stock::text ( "Add physics body" );
	made.description = stock::text ( "Gives an entity a rigid body and a collider fitted to what it shows: a box for a cube, a ball for a sphere, a cylinder or a cone for those, a thin static box for a plane, and a box or a circle for a 2D shape. It is one step." );
	made.menu = stock::text ( "Entity/Physics body" );
	made.keywords = stock::text ( "physics rigid body collider collision gravity fall dynamic static kinematic" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.run = making_body;
	actions_register ( registry, made, why );

	const char* flats [ MAKING_FLAT_KINDS ] = { "box", "circle", "sprite", "tile_map", "light", "global_light", "camera" };
	action_argument flat = actions_argument ( "kind", argument_kind::CHOICE, "What to make: a box or circle shape, a sprite, a tile map, a point light, a global light or a 2D camera", true, nullptr );

	for ( const char* one : flats )
		flat.choices.push ( stock::text ( one ) );

	made.arguments.clear ( );
	made.arguments.push ( flat );
	made.arguments.push ( actions_argument ( "x", argument_kind::NUMBER, "Where across, in units", false, "0" ) );
	made.arguments.push ( actions_argument ( "y", argument_kind::NUMBER, "Where up, in units", false, "0" ) );
	made.arguments.push ( actions_argument ( "picture", argument_kind::TEXT, "For a sprite or a tile map, a picture in the game's folder, relative to it", false, "" ) );
	made.arguments.push ( actions_argument ( "parent", argument_kind::ENTITY, "The entity to make it under, as @id; none for the top", false, "none" ) );
	made.name = stock::text ( "entity_create_2d" );
	made.title = stock::text ( "Create 2D object" );
	made.description = stock::text ( "Makes a named entity for a 2D scene where asked: a box or a circle shape, a sprite, a tile map sixteen tiles square, a warm point light, a dim global light or a 2D camera. It is selected and is one step." );
	made.menu = stock::text ( "Entity/2D object" );
	made.keywords = stock::text ( "box circle shape sprite picture tile tilemap map light lamp global ambient camera 2d flat add new" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	made.journaled = true;
	made.run = making_flat;
	actions_register ( registry, made, why );

}

int32_t workshop::making_flat_kind ( const char* name ) {

	const char* flats [ MAKING_FLAT_KINDS ] = { "box", "circle", "sprite", "tile_map", "light", "global_light", "camera" };

	for ( int32_t i = 0; name && i < MAKING_FLAT_KINDS; i++ )
		if ( stock::text ( name ) == flats [ i ] )
			return i;

	return -1;

}

bool workshop::making_flat ( action_context& at, const action_values& given, action_result& out ) {

	const char* titles [ MAKING_FLAT_KINDS ] = { "\"Box\"", "\"Circle\"", "\"Sprite\"", "\"Tile map\"", "\"Light\"", "\"Global light\"", "\"Camera\"" };
	int32_t kind = making_flat_kind ( given.get ( "kind" ) );
	uint64_t parent = actions_id ( given.get ( "parent" ) );
	const char* x = given.get ( "x" );
	const char* y = given.get ( "y" );
	const char* path = given.get ( "picture" );
	stock::text picture;

	if ( kind < 0 ) {

		out.message = stock::text ( "the kind is box, circle, sprite, tile_map, light, global_light or camera" );

		return false;

	}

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
	stock::text quoted = stock::text ( stock::writer ( ).letter ( '"' ).add ( picture ).letter ( '"' ).get ( ) );

	place.add ( x && x [ 0 ] ? x : "0" ).letter ( ' ' ).add ( y && y [ 0 ] ? y : "0" ).add ( " 0" );

	bool fine = journal_set ( *at.doc, id, "name.value", titles [ kind ] ) && journal_set ( *at.doc, id, "position.value", place.get ( ) );

	if ( kind < MAKING_FLAT_SPRITE )
		fine = fine && journal_set ( *at.doc, id, "shape_2d.kind", kind == 0 ? "0" : "1" ) && journal_set ( *at.doc, id, "shape_2d.color", "0.82 0.82 0.84 1" );
	else if ( kind == MAKING_FLAT_SPRITE )
		fine = fine && journal_set ( *at.doc, id, "sprite_2d.color", "1 1 1 1" ) && ( picture.empty ( ) || journal_set ( *at.doc, id, "sprite_2d.picture", quoted.get ( ) ) );
	else if ( kind == MAKING_FLAT_TILES )
		fine = fine && journal_set ( *at.doc, id, "tile_map_2d.width", "16" ) && ( picture.empty ( ) || journal_set ( *at.doc, id, "tile_map_2d.picture", quoted.get ( ) ) );
	else if ( kind == MAKING_FLAT_LIGHT )
		fine = fine && journal_set ( *at.doc, id, "light_2d.kind", "0" );
	else if ( kind == MAKING_FLAT_GLOBAL )
		fine = fine && journal_set ( *at.doc, id, "light_2d.kind", "1" ) && journal_set ( *at.doc, id, "light_2d.color", "0.4 0.42 0.5 1" );
	else
		fine = fine && journal_set ( *at.doc, id, "camera_2d.height", "10" );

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
	stock::text named = stock::text ( stock::writer ( ).letter ( '"' ).add ( stock::path_stem ( relative ) ).letter ( '"' ).get ( ) );
	stock::text placed = stock::text ( stock::writer ( ).letter ( '"' ).add ( relative ).letter ( '"' ).get ( ) );
	stock::writer size;

	size.fixed ( static_cast < double > ( read.width ) / static_cast < double > ( read.height ), 3 ).add ( " 1" );

	bool fine = journal_set ( *at.doc, id, "name.value", named.get ( ) ) && journal_set ( *at.doc, id, "position.value", "0 0 0" ) && journal_set ( *at.doc, id, "sprite_3d.picture", placed.get ( ) ) && journal_set ( *at.doc, id, "sprite_3d.size", size.get ( ) ) && journal_set ( *at.doc, id, "sprite_3d.facing", "2" );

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
	const char* kinds [ 3 ] = { "dynamic", "kinematic", "static" };
	const char* asked = given.get ( "kind" );
	int32_t kind = 0;

	if ( !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	for ( int32_t i = 0; i < 3; i++ )
		if ( asked && stock::equal ( asked, kinds [ i ] ) )
			kind = i;

	const world::world& in = *at.doc->in;
	bool flat = ( in.types.shape_2d >= 0 && world::world_has ( in, one, in.types.shape_2d ) ) || ( in.types.position_2d >= 0 && world::world_has ( in, one, in.types.position_2d ) );
	stock::writer chosen;
	bool fine = true;

	chosen.number ( kind );

	if ( flat ) {

		uint32_t look = 0;

		if ( world::world_has ( in, one, in.types.shape_2d ) )
			stock::bytes_copy ( &look, world::world_read ( in, one, in.types.shape_2d ), 4 );

		fine = journal_set ( *at.doc, id, "rigid_body_2d.kind", chosen.get ( ) ) && journal_set ( *at.doc, id, "collider_2d.shape", look == lathe::SHAPE_2D_CIRCLE ? "1" : "0" );
		out.message = stock::text ( stock::writer ( ).add ( "gave it a " ).add ( kinds [ kind ] ).add ( look == lathe::SHAPE_2D_CIRCLE ? " 2D body with a circle collider" : " 2D body with a box collider" ).get ( ) );

	} else {

		uint32_t look = lathe::MESH_3D_CUBE;
		const char* shapes [ 5 ] = { "0", "1", "0", "3", "4" };
		const char* names [ 5 ] = { "box", "ball", "thin box", "cylinder", "cone" };

		if ( in.types.mesh_3d >= 0 && world::world_has ( in, one, in.types.mesh_3d ) )
			stock::bytes_copy ( &look, world::world_read ( in, one, in.types.mesh_3d ), 4 );

		if ( look > lathe::MESH_3D_CONE )
			look = lathe::MESH_3D_CUBE;

		if ( look == lathe::MESH_3D_PLANE ) {

			chosen.clear ( );
			chosen.number ( 2 );

		}

		fine = journal_set ( *at.doc, id, "rigid_body_3d.kind", chosen.get ( ) ) && journal_set ( *at.doc, id, "collider_3d.shape", shapes [ look ] );

		if ( fine && look == lathe::MESH_3D_PLANE )
			fine = journal_set ( *at.doc, id, "collider_3d.size", "1 0.02 1" ) && journal_set ( *at.doc, id, "collider_3d.center", "0 -0.01 0" );

		out.message = stock::text ( stock::writer ( ).add ( "gave it a " ).add ( look == lathe::MESH_3D_PLANE ? "static" : kinds [ kind ] ).add ( " body with a " ).add ( names [ look ] ).add ( " collider" ).get ( ) );

	}

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );

	return true;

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
	stock::text named = stock::text ( stock::writer ( ).letter ( '"' ).add ( stock::path_stem ( relative ) ).letter ( '"' ).get ( ) );
	stock::text placed = stock::text ( stock::writer ( ).letter ( '"' ).add ( relative ).letter ( '"' ).get ( ) );
	bool fine = journal_set ( *at.doc, id, "name.value", named.get ( ) ) && journal_set ( *at.doc, id, "position.value", "0 0 0" ) && journal_set ( *at.doc, id, "model_3d.path", placed.get ( ) );

	if ( fine && parent )
		fine = journal_move ( *at.doc, id, parent, 0 );

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "made " ).add ( stock::path_stem ( relative ) ).add ( " from " ).add ( relative ).add ( ", " ).number ( shape.vertices.count ( ) ).add ( " points in " ).number ( shape.parts.count ( ) ).add ( shape.parts.count ( ) == 1 ? " part" : " parts" ).get ( ) );

	return true;

}

int32_t workshop::making_kind ( const char* name ) {

	const char* kinds [ MAKING_KINDS ] = { "cube", "sphere", "plane", "cylinder", "cone", "camera", "light", "point_light", "spot_light", "area_light", "sky", "sprite" };

	for ( int32_t i = 0; i < MAKING_KINDS; i++ )
		if ( name && stock::equal ( name, kinds [ i ] ) )
			return i;

	return -1;

}

bool workshop::making_object ( action_context& at, const action_values& given, action_result& out ) {

	const char* titles [ MAKING_KINDS ] = { "\"Cube\"", "\"Sphere\"", "\"Plane\"", "\"Cylinder\"", "\"Cone\"", "\"Camera\"", "\"Sun\"", "\"Point light\"", "\"Spot light\"", "\"Area light\"", "\"Sky\"", "\"Sprite\"" };
	int32_t kind = making_kind ( given.get ( "kind" ) );
	uint64_t parent = actions_id ( given.get ( "parent" ) );

	if ( kind < 0 ) {

		out.message = stock::text ( "the kind is cube, sphere, plane, cylinder, cone, camera, light, point_light, spot_light, area_light, sky or sprite" );

		return false;

	}

	uint64_t id = journal_create ( *at.doc );
	bool fine = journal_set ( *at.doc, id, "name.value", titles [ kind ] );

	if ( kind < 5 ) {

		stock::writer shape;

		shape.number ( kind );
		fine = fine && journal_set ( *at.doc, id, "position.value", kind == 2 ? "0 0 0" : "0 0.5 0" ) && journal_set ( *at.doc, id, "mesh_3d.shape", shape.get ( ) ) && journal_set ( *at.doc, id, "mesh_3d.color", kind == 2 ? "0.45 0.47 0.5 1" : "0.82 0.82 0.84 1" );

		if ( kind == 2 )
			fine = fine && journal_set ( *at.doc, id, "scale.value", "10 1 10" );

	} else if ( kind == 5 ) {

		fine = fine && journal_set ( *at.doc, id, "position.value", "0 3 8" ) && journal_set ( *at.doc, id, "rotation.value", "-0.17 0 0 0.985" ) && journal_set ( *at.doc, id, "camera_3d.field_y", "60" );

	} else if ( kind == MAKING_SUN ) {

		fine = fine && journal_set ( *at.doc, id, "position.value", "0 6 0" ) && journal_set ( *at.doc, id, "rotation.value", "-0.4215 0.2223 0.1074 0.8721" ) && journal_set ( *at.doc, id, "light_3d.kind", "0" );

	} else if ( kind == MAKING_SUN + 1 ) {

		fine = fine && journal_set ( *at.doc, id, "position.value", "0 2.5 0" ) && journal_set ( *at.doc, id, "light_3d.kind", "1" ) && journal_set ( *at.doc, id, "light_3d.color", "1 0.86 0.66 1" ) && journal_set ( *at.doc, id, "light_3d.intensity", "1.5" ) && journal_set ( *at.doc, id, "light_3d.range", "8" );

	} else if ( kind == MAKING_SPOT + 1 ) {

		fine = fine && journal_set ( *at.doc, id, "position.value", "0 3 0" ) && journal_set ( *at.doc, id, "rotation.value", "-0.7071068 0 0 0.7071068" ) && journal_set ( *at.doc, id, "light_3d.kind", "3" ) && journal_set ( *at.doc, id, "light_3d.color", "1 1 1 1" ) && journal_set ( *at.doc, id, "light_3d.intensity", "6" ) && journal_set ( *at.doc, id, "light_3d.range", "12" ) && journal_set ( *at.doc, id, "light_3d.size", "2 1" );

	} else if ( kind == MAKING_SKY ) {

		fine = fine && journal_set ( *at.doc, id, "sky_3d.intensity", "1" );

	} else if ( kind == MAKING_SPRITE ) {

		fine = fine && journal_set ( *at.doc, id, "position.value", "0 0 0" ) && journal_set ( *at.doc, id, "sprite_3d.facing", "2" ) && journal_set ( *at.doc, id, "sprite_3d.color", "0.82 0.82 0.84 1" );

	} else {

		fine = fine && journal_set ( *at.doc, id, "position.value", "0 4 3" ) && journal_set ( *at.doc, id, "rotation.value", "-0.5 0 0 0.866" ) && journal_set ( *at.doc, id, "light_3d.kind", "2" ) && journal_set ( *at.doc, id, "light_3d.color", "1 1 1 1" ) && journal_set ( *at.doc, id, "light_3d.intensity", "2" ) && journal_set ( *at.doc, id, "light_3d.range", "12" ) && journal_set ( *at.doc, id, "light_3d.cone", "50" ) && journal_set ( *at.doc, id, "light_3d.inner", "35" );

	}

	if ( fine && parent )
		fine = journal_move ( *at.doc, id, parent, 0 );

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "created a " ).add ( given.get ( "kind" ) ).get ( ) );

	return true;

}