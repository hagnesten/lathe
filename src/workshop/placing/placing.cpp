#include "workshop/placing/placing.h"
#include "workshop/making/making.h"
#include "workshop/browsing/browsing.h"
#include "content/kinds/kinds.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::placing_register ( action_registry& registry ) {

	actions_row ( registry, {
		.name = "entity_place",
		.title = "Place file in the scene",
		.description = "Makes an entity from a file of the game where asked, named after the file: a picture becomes a sprite, flat in 2D or an upright card in 3D, a model a model entity and a sound a sound in the world. It is selected and is one step.",
		.keywords = "place drop drag add picture sprite model sound file asset instantiate",
		.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
		.run = placing_place,
		.arguments = {
			{ .name = "path", .tip = "A picture, model or sound in the game's folder, relative to it or whole", .required = true },
			{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
			{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
			{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Where toward the eye, in units", .fallback = "0" },
			{ .name = "space", .kind = argument_kind::CHOICE, .tip = "2d makes a picture a sprite flat in the scene; 3d makes it an upright card", .fallback = "2d", .choices = "2d 3d" },
			{ .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity to make it under, as @id; none for the top", .fallback = "none" }
		}
	} );

}

bool workshop::placing_at ( action_context& at, uint64_t id, const char* x, const char* y, const char* z ) {

	stock::writer place;

	place.add ( x && x [ 0 ] ? x : "0" ).letter ( ' ' ).add ( y && y [ 0 ] ? y : "0" ).letter ( ' ' ).add ( z && z [ 0 ] ? z : "0" );

	return journal_set ( *at.doc, id, "position.value", place.get ( ) );

}

bool workshop::placing_place ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path ( given.get ( "path" ) ? given.get ( "path" ) : "" );
	stock::text root = browsing_root ( *at.game );
	stock::text relative;
	content::asset_kind kind = content::kinds_of ( path );
	bool flat = !given.get ( "space" ) || stock::text ( given.get ( "space" ) ) == "2d";
	const char* parent = given.get ( "parent" ) ? given.get ( "parent" ) : "none";
	action_values passed;

	if ( !making_relative ( root, path, relative ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the file must be inside the game's folder, " ).add ( root ).get ( ) );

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

	if ( kind != content::asset_kind::PICTURE && kind != content::asset_kind::SOUND ) {

		out.message = stock::text ( stock::writer ( ).add ( "only pictures, models and sounds can be placed; " ).add ( stock::path_name ( relative ) ).add ( " is " ).add ( kind == content::asset_kind::NONE ? "not one of them" : content::kinds_name ( kind ) ).get ( ) );

		return false;

	}

	uint64_t id = journal_create ( *at.doc );
	stock::text named ( stock::writer ( ).letter ( '"' ).add ( stock::path_stem ( relative ) ).letter ( '"' ).get ( ) );
	stock::text quoted ( stock::writer ( ).letter ( '"' ).add ( relative ).letter ( '"' ).get ( ) );
	bool fine = journal_set ( *at.doc, id, "name.value", named.get ( ) ) && placing_at ( at, id, given.get ( "x" ), given.get ( "y" ), kind == content::asset_kind::PICTURE ? "0" : given.get ( "z" ) );

	if ( kind == content::asset_kind::PICTURE )
		fine = fine && journal_set ( *at.doc, id, "sprite_2d.color", "1 1 1 1" ) && journal_set ( *at.doc, id, "sprite_2d.picture", quoted.get ( ) );
	else
		fine = fine && journal_set ( *at.doc, id, "sound_3d.clip", quoted.get ( ) );

	uint64_t under = actions_id ( parent );

	if ( fine && under )
		fine = journal_move ( *at.doc, id, under, 0 );

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "placed " ).add ( stock::path_stem ( relative ) ).add ( kind == content::asset_kind::PICTURE ? " as a sprite" : " as a sound" ).get ( ) );

	return true;

}