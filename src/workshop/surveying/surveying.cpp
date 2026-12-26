#include "workshop/surveying/surveying.h"
#include "workshop/placing/placing.h"
#include "workshop/rigging/rigging.h"
#include "play/drawing/drawing.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/strings/writer/writer.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/queries/queries.h"

void workshop::surveying_register ( action_registry& registry ) {

	const argument_row latitude = { .name = "latitude", .kind = argument_kind::NUMBER, .tip = "Degrees north of the equator; south is below 0", .required = true };
	const argument_row longitude = { .name = "longitude", .kind = argument_kind::NUMBER, .tip = "Degrees east of Greenwich; west is below 0", .required = true };
	const argument_row height = { .name = "height", .kind = argument_kind::NUMBER, .tip = "Units above the WGS 84 ellipsoid that GPS uses", .fallback = "0" };
	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity, as @id; the selected one when left out" };
	const action_row rows [ ] = {
		{
			.name = "earth_set",
			.title = "Set the scene's place on Earth",
			.description = "Makes an entity at the middle of the scene that says which latitude and longitude it is, or changes the one there is. East is x, up is y and north is negative z. It is one step.",
			.keywords = "georeference gps wgs84 coordinates map world location",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = surveying_make,
			.arguments = { latitude, longitude, height }
		},
		{
			.name = "earth_move",
			.title = "Move to a latitude and longitude",
			.description = "Moves an entity to a real place, worked out from the scene's place on Earth with the Earth's curve. It is one step.",
			.keywords = "georeference gps wgs84 coordinates map place",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = surveying_move,
			.arguments = { id, latitude, longitude, height }
		},
		{
			.name = "earth_where",
			.title = "Show latitude and longitude",
			.description = "Tells the latitude, longitude and height an entity stands at.",
			.keywords = "georeference gps wgs84 coordinates map where",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = surveying_where,
			.arguments = { id }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::surveying_level ( action_context& at, lathe::earth_place& level, lathe::vector3d& origin, action_result& out ) {

	world::world& in = *at.doc->in;
	world::query_walk walk;
	world::query_chunk chunk;

	while ( in.types.earth_place >= 0 && world::query_each ( in, in.types.earth_place, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			if ( !world::cells_read ( in, chunk.ids [ r ], in.types.earth_place, level ) )
				continue;

			stock::vector3d place = play::drawing_place ( in, chunk.ids [ r ] ).position;

			origin = { place.x, place.y, place.z };

			return true;

		}

	}

	out.message = stock::text ( "the scene has no place on Earth; earth_set gives it one" );

	return false;

}

bool workshop::surveying_make ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	world::world& in = *doc.in;
	world::query_walk walk;
	world::query_chunk chunk;
	const char* names [ 3 ] = { "latitude", "longitude", "height" };
	uint64_t id = 0;

	while ( !id && in.types.earth_place >= 0 && world::query_each ( in, in.types.earth_place, walk, chunk ) )
		if ( chunk.count > 0 )
			id = world::scene_key ( in, chunk.ids [ 0 ] );

	bool fine = true;

	if ( !id ) {

		id = journal_create ( doc );
		fine = id != 0 && journal_set ( doc, id, "name.value", "\"Place on Earth\"" ) && journal_set ( doc, id, "position.value", "0 0 0" );

	}

	for ( const char* name : names )
		fine = fine && journal_set ( doc, id, stock::writer ( ).add ( "earth_place." ).add ( name ).get ( ), given.get ( name ) );

	if ( !fine ) {

		out.message = doc.problem;

		return false;

	}

	out.value = stock::writer ( ).letter ( '@' ).natural ( id ).take ( );
	out.message = stock::text ( "earth_move puts entities at real places" );

	return true;

}

bool workshop::surveying_move ( action_context& at, const action_values& given, action_result& out ) {

	document& doc = *at.doc;
	const world::world& in = *doc.in;
	uint64_t id = 0;
	world::entity one = rigging_entity ( at, given, "id", id, out );
	lathe::earth_place level;
	lathe::vector3d origin;
	lathe::earth_spot spot;

	if ( !one.valid ( ) || !surveying_level ( at, level, origin, out ) )
		return false;

	if ( world::world_has ( in, one, in.types.position_2d ) || world::world_has ( in, one, in.types.earth_place ) ) {

		out.message = stock::text ( "choose an entity with a 3D position other than the place on Earth" );

		return false;

	}

	spot.latitude = rigging_number ( given, "latitude", 0.0 );
	spot.longitude = rigging_number ( given, "longitude", 0.0 );
	spot.height = rigging_number ( given, "height", 0.0 );

	if ( spot.latitude < -90.0 || spot.latitude > 90.0 || spot.longitude < -360.0 || spot.longitude > 360.0 ) {

		out.message = stock::text ( "latitude goes from -90 to 90 and longitude from -180 to 180" );

		return false;

	}

	lathe::vector3d wanted = lathe::earth_to_scene ( level, origin, spot );
	stock::vector3d place = { wanted.x, wanted.y, wanted.z };
	world::entity parent = world::hierarchy_parent ( in, one );

	if ( parent.valid ( ) ) {

		world::placed_transform above = play::drawing_place ( in, parent );
		stock::vector3 inside = stock::rotate ( stock::conjugate ( above.rotation ), stock::relative ( place, above.position ) );

		place = { above.scale.x != 0.0f ? inside.x / above.scale.x : 0.0, above.scale.y != 0.0f ? inside.y / above.scale.y : 0.0, above.scale.z != 0.0f ? inside.z / above.scale.z : 0.0 };

	}

	if ( !journal_set ( doc, id, "position.value", stock::writer ( ).real ( place.x ).letter ( ' ' ).real ( place.y ).letter ( ' ' ).real ( place.z ).get ( ) ) ) {

		out.message = doc.problem;

		return false;

	}

	out.message = stock::writer ( ).add ( "moved to " ).fixed ( wanted.x, 2 ).letter ( ' ' ).fixed ( wanted.y, 2 ).letter ( ' ' ).fixed ( wanted.z, 2 ).take ( );

	return true;

}

bool workshop::surveying_where ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = rigging_entity ( at, given, "id", id, out );
	lathe::earth_place level;
	lathe::vector3d origin;

	if ( !one.valid ( ) || !surveying_level ( at, level, origin, out ) )
		return false;

	stock::vector3d place = play::drawing_place ( *at.doc->in, one ).position;
	lathe::earth_spot spot = lathe::earth_from_scene ( level, origin, { place.x, place.y, place.z } );

	out.value = stock::writer ( ).fixed ( spot.latitude, 8 ).letter ( ' ' ).fixed ( spot.longitude, 8 ).letter ( ' ' ).fixed ( spot.height, 3 ).take ( );
	out.message = stock::writer ( ).add ( "latitude " ).fixed ( spot.latitude, 6 ).add ( ", longitude " ).fixed ( spot.longitude, 6 ).add ( ", height " ).fixed ( spot.height, 2 ).take ( );

	return true;

}