#include "workshop/placing/placing.h"
#include "workshop/plugging/plugging.h"
#include "workshop/filling/filling.h"
#include "workshop/filming/filming.h"
#include "workshop/making/making.h"
#include "workshop/patterning/patterning.h"
#include "workshop/browsing/browsing.h"
#include "workshop/latching/latching.h"
#include "workshop/measuring/measuring.h"
#include "play/drawing/drawing.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/nesting/nesting.h"
#include "content/kinds/kinds.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::placing_register ( action_registry& registry ) {

	actions_row ( registry, {
		.name = "entity_place",
		.title = "Place file in the scene",
		.description = "Makes an entity from a file of the game where asked, named after the file: a picture becomes a sprite, flat in 2D or an upright card in 3D, a model a model entity, a sound a sound in the world, a film a screen that plays it, and a pattern or another scene a copy of it. It is selected and is one step.",
		.keywords = "place drop drag add picture sprite model sound film video file asset instantiate nested scene level instance",
		.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
		.run = placing_place,
		.arguments = {
			{ .name = "path", .tip = "A picture, model, sound, film, pattern or scene in the game's folder, relative to it or whole", .required = true },
			{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
			{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
			{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Where toward the eye, in units", .fallback = "0" },
			{ .name = "space", .kind = argument_kind::CHOICE, .tip = "2d makes a picture a sprite flat in the scene; 3d makes it an upright card", .fallback = "2d", .choices = "2d 3d" },
			{ .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity to make it under, as @id; none for the top", .fallback = "none" },
			{ .name = "rest", .tip = "The way a surface at that place faces, such as \"0 1 0\" for a floor: a model or pattern is moved off it until it touches" }
		}
	} );

}

bool workshop::placing_at ( action_context& at, uint64_t id, const char* x, const char* y, const char* z ) {

	const world::world& in = *at.doc->in;
	world::entity one = world::scenes_find ( in, id );
	bool flat = one.valid ( ) && world::world_has ( in, one, in.types.position_2d );
	stock::writer place;

	place.add ( x && x [ 0 ] ? x : "0" ).letter ( ' ' ).add ( y && y [ 0 ] ? y : "0" );

	if ( !flat )
		place.letter ( ' ' ).add ( z && z [ 0 ] ? z : "0" );

	return journal_set ( *at.doc, id, flat ? "position_2d.value" : "position.value", place.get ( ) );

}

bool workshop::placing_place ( action_context& at, const action_values& given, action_result& out ) {

	if ( !placing_make ( at, given, out ) || !placing_rest ( at, given, out ) )
		return false;

	if ( stock::equal ( given.get ( "space" ), "3d" ) )
		plugging_join ( *at.doc, actions_id ( out.value.get ( ) ) );

	return true;

}

bool workshop::placing_rest ( action_context& at, const action_values& given, action_result& out ) {

	const char* rest = given.get ( "rest" );
	double facing [ 3 ] = { };

	if ( !rest || !rest [ 0 ] )
		return true;

	if ( !measuring_numbers ( rest, facing ) || ( facing [ 0 ] == 0.0 && facing [ 1 ] == 0.0 && facing [ 2 ] == 0.0 ) ) {

		out.message = stock::text ( "rest is the way the surface faces, three numbers such as \"0 1 0\"" );

		return false;

	}

	const world::world& in = *at.doc->in;
	uint64_t id = actions_id ( out.value.get ( ) );
	world::entity one = world::scenes_find ( in, id );
	stock::vector3 normal = stock::normalize ( stock::vector3 { static_cast < float > ( facing [ 0 ] ), static_cast < float > ( facing [ 1 ] ), static_cast < float > ( facing [ 2 ] ) } );
	latch_shelf shelf;

	latching_root ( shelf, browsing_root ( *at.game ) );

	stock::vector3 shift = normal * latching_foot ( shelf, in, one, normal );

	if ( shift.x == 0.0f && shift.y == 0.0f && shift.z == 0.0f )
		return true;

	world::entity parent = world::hierarchy_parent ( in, one );

	if ( parent.valid ( ) ) {

		world::placed_transform above = play::drawing_place ( in, parent );

		if ( above.scale.x == 0.0f || above.scale.y == 0.0f || above.scale.z == 0.0f )
			return true;

		shift = stock::rotate ( stock::conjugate ( above.rotation ), shift );
		shift = { shift.x / above.scale.x, shift.y / above.scale.y, shift.z / above.scale.z };

	}

	const char* names [ 3 ] = { "x", "y", "z" };
	float moves [ 3 ] = { shift.x, shift.y, shift.z };
	stock::text places [ 3 ];

	for ( int32_t i = 0; i < 3; i++ ) {

		const char* letters = given.get ( names [ i ] );
		double value = 0.0;

		if ( letters )
			stock::scan_real ( letters, stock::length ( letters ), value );

		places [ i ] = stock::writer ( ).real ( stock::round ( ( value + static_cast < double > ( moves [ i ] ) ) * 1000.0 ) / 1000.0 ).take ( );

	}

	return placing_at ( at, id, places [ 0 ].get ( ), places [ 1 ].get ( ), places [ 2 ].get ( ) );

}

bool workshop::placing_make ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path ( given.get ( "path" ) );
	stock::text root = browsing_root ( *at.game );
	stock::text relative;
	content::asset_kind kind = content::kinds_of ( path );
	bool flat = !given.get ( "space" ) || stock::text ( given.get ( "space" ) ) == "2d";
	const char* parent = given.get ( "parent" ) ? given.get ( "parent" ) : "none";
	action_values passed;

	if ( kind == content::asset_kind::SPLATS )
		kind = content::asset_kind::MODEL;

	if ( path.ends ( PATTERNS_EXTENSION ) || path.ends ( NESTING_EXTENSION ) )
		return patterning_place ( at, given, out );

	if ( !making_relative ( root, path, relative ) ) {

		out.message = stock::writer ( ).add ( "the file must be inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	if ( kind == content::asset_kind::MODEL || ( kind == content::asset_kind::PICTURE && !flat ) ) {

		passed.names.push ( stock::text ( "path" ) );
		passed.values.push ( relative );
		passed.names.push ( stock::text ( "parent" ) );
		passed.values.push ( stock::text ( parent ) );

		if ( !( kind == content::asset_kind::MODEL ? making_model ( at, passed, out ) : making_sprite ( at, passed, out ) ) )
			return false;

		return placing_at ( at, actions_id ( out.value.get ( ) ), given.get ( "x" ), given.get ( "y" ), given.get ( "z" ) );

	}

	if ( kind == content::asset_kind::FILM )
		return filming_place ( at, given, out );

	if ( kind != content::asset_kind::PICTURE && kind != content::asset_kind::SOUND ) {

		out.message = stock::writer ( ).add ( "only pictures, models, sounds, films, patterns and scenes can be placed; " ).add ( stock::path_name ( relative ) ).add ( " is " ).add ( kind == content::asset_kind::NONE ? "not one of them" : content::kinds_name ( kind ) ).take ( );

		return false;

	}

	uint64_t id = journal_create ( *at.doc );
	entity_filler made ( *at.doc, id );

	made.text ( "name.value", stock::path_stem ( relative ) );

	bool fine = made.fine && placing_at ( at, id, given.get ( "x" ), given.get ( "y" ), kind == content::asset_kind::PICTURE ? "0" : given.get ( "z" ) );

	if ( fine && kind == content::asset_kind::PICTURE )
		fine = made.set ( "sprite_2d.color", "1 1 1 1" ).text ( "sprite_2d.picture", relative ).fine;
	else if ( fine )
		fine = made.text ( "sound_3d.clip", relative ).fine;
	uint64_t under = actions_id ( parent );

	if ( fine && under )
		fine = journal_move ( *at.doc, id, under, 0 );

	if ( !fine )
		return false;

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::writer ( ).add ( "placed " ).add ( stock::path_stem ( relative ) ).add ( kind == content::asset_kind::PICTURE ? " as a sprite" : " as a sound" ).take ( );

	return true;

}