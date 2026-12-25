#include "workshop/contouring/contouring.h"
#include "workshop/filling/filling.h"
#include "workshop/browsing/browsing.h"
#include "workshop/journal/journal.h"
#include "workshop/rigging/rigging.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "image/silhouette/silhouette.h"
#include "os/files/files/files.h"
#include "physics/geometry/outlines/outlines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::contouring_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "outline_add",
			.title = "Add 2D outline",
			.description = "Gives an entity a 2D collider of its own shape: a square to start from, or a line of ground 8 meters long. Its points are dragged in the 2D scene view. It is one step.",
			.menu = "Entity/2D tools/2D outline",
			.keywords = "physics 2D polygon edge chain collider ground terrain points shape",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = contouring_add,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity, as @id; none to make one", .fallback = "none" },
				{ .name = "open", .kind = argument_kind::TRUTH, .tip = "Make it a line of ground, not a filled shape", .fallback = "false" }
			}
		},
		{
			.name = "outline_point",
			.title = "Edit outline point",
			.description = "Moves, adds or removes one point of a 2D outline. It is one step.",
			.keywords = "physics 2D polygon collider corner vertex insert delete move",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = contouring_point,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the outline_2d, as @id", .required = true },
				{ .name = "index", .kind = argument_kind::WHOLE, .tip = "Which point, from 0; none for one past the last" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in the entity's frame; none keeps a moved point's and puts a new one between its neighbors" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in the entity's frame; none as for x" },
				{ .name = "edit", .kind = argument_kind::CHOICE, .tip = "move puts the point at x and y, insert adds one before it, remove takes it out", .fallback = "move", .choices = "move insert remove" }
			}
		},
		{
			.name = "outline_trace",
			.title = "Trace sprite outline",
			.description = "Gives an entity a 2D collider that follows the edge of its sprite's frame, where the picture is at least half opaque. It takes the largest piece and fills its holes. It is one step.",
			.menu = "Entity/2D tools/Trace sprite outline",
			.keywords = "physics 2D sprite polygon collider generate alpha silhouette auto",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = contouring_trace,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the sprite_2d, as @id", .required = true },
				{ .name = "tolerance", .kind = argument_kind::NUMBER, .tip = "How far the outline may stray from the picture's edge, in pixels; it grows until 32 points are enough", .fallback = CONTOURING_TOLERANCE, .least = 0.0, .most = 1000.0 }
			}
		},
		{
			.name = "outline_ribbon",
			.title = "Dress outline",
			.description = "Draws a 2D outline with pictures: one laid along its sides, one repeated inside a closed one. Terrain, platforms and pipes keep their pictures as the points are dragged. It is one step.",
			.keywords = "terrain spline curve platform ground grass strip texture fill shape draw 2D",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = contouring_ribbon,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the outline_2d, as @id", .required = true },
				{ .name = "edge", .tip = "The picture along the sides, its top on the outside" },
				{ .name = "fill", .tip = "The picture inside a closed outline" },
				{ .name = "width", .kind = argument_kind::NUMBER, .tip = "How thick the edge is, in units", .least = 0.0 },
				{ .name = "length", .kind = argument_kind::NUMBER, .tip = "How long one repeat of the edge is, in units", .least = 0.01 },
				{ .name = "tile", .kind = argument_kind::NUMBER, .tip = "How large one repeat of the fill is, in units", .least = 0.01 }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::contouring_read ( const world::world& in, world::entity one, lathe::outline_2d& out ) {

	const uint8_t* cell = in.types.outline_2d >= 0 ? world::world_read ( in, one, in.types.outline_2d ) : nullptr;

	if ( !cell )
		return false;

	stock::bytes_copy ( &out, cell, sizeof ( out ) );
	out.count = stock::min ( out.count, static_cast < uint32_t > ( LATHE_OUTLINE_POINTS ) );

	return true;

}

bool workshop::contouring_write ( document& doc, uint64_t id, const lathe::outline_2d& outline ) {

	stock::writer points;
	stock::writer count;

	for ( const lathe::vector2& point : outline.points )
		points.real ( static_cast < double > ( point.x ) ).letter ( ' ' ).real ( static_cast < double > ( point.y ) ).letter ( ' ' );

	count.natural ( outline.count );

	return journal_set ( doc, id, "outline_2d.points", points.get ( ) ) && journal_set ( doc, id, "outline_2d.count", count.get ( ) ) && journal_set ( doc, id, "outline_2d.closed", outline.closed ? "true" : "false" );

}

stock::vector2 workshop::contouring_between ( const lathe::outline_2d& outline, int32_t index ) {

	int32_t count = static_cast < int32_t > ( outline.count );

	auto at = [ & ] ( int32_t i ) {

		return stock::vector2 { outline.points [ i ].x, outline.points [ i ].y };

	};

	if ( count < CONTOURING_LEAST )
		return count == 0 ? stock::vector2 { 0.0f, 0.0f } : at ( 0 ) + stock::vector2 { 1.0f, 0.0f };

	if ( outline.closed )
		return ( at ( ( index + count - 1 ) % count ) + at ( index % count ) ) * 0.5f;

	if ( index == 0 )
		return at ( 0 ) * 2.0f - at ( 1 );

	if ( index == count )
		return at ( count - 1 ) * 2.0f - at ( count - 2 );

	return ( at ( index - 1 ) + at ( index ) ) * 0.5f;

}

void workshop::contouring_insert ( lathe::outline_2d& outline, int32_t index, stock::vector2 point ) {

	for ( int32_t i = static_cast < int32_t > ( outline.count ); i > index; i-- )
		outline.points [ i ] = outline.points [ i - 1 ];

	outline.points [ index ] = { point.x, point.y };
	outline.count++;

}

void workshop::contouring_remove ( lathe::outline_2d& outline, int32_t index ) {

	outline.count--;

	for ( int32_t i = index; i < static_cast < int32_t > ( outline.count ); i++ )
		outline.points [ i ] = outline.points [ i + 1 ];

	outline.points [ outline.count ] = { 0.0f, 0.0f };

}

bool workshop::contouring_fit ( const stock::list < stock::vector2 >& traced, float tolerance, float coarsest, stock::list < stock::vector2 >& out ) {

	for ( float reach = tolerance; reach <= coarsest; reach = stock::max ( reach * CONTOURING_COARSER, 0.5f ) ) {

		image::silhouette_simplify ( traced, reach, out );
		physics::outlines_clean ( out, true );

		if ( out.count ( ) < 3 )
			return false;

		if ( out.count ( ) <= LATHE_OUTLINE_POINTS && !physics::outlines_cross ( out ) )
			return true;

	}

	return false;

}

bool workshop::contouring_add ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	const world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, id );
	bool open = stock::equal ( given.get ( "open" ), "true" );
	const lathe::vector2 ground [ 5 ] = { { -4.0f, 0.0f }, { -2.0f, 0.0f }, { 0.0f, 0.0f }, { 2.0f, 0.0f }, { 4.0f, 0.0f } };
	lathe::outline_2d outline;

	if ( id && !one.valid ( ) ) {

		out.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	if ( id && world::world_has ( in, one, in.types.outline_2d ) ) {

		out.message = stock::text ( "the entity already has a 2D outline" );

		return false;

	}

	if ( open ) {

		stock::bytes_zero ( outline.points, sizeof ( outline.points ) );
		stock::bytes_copy ( outline.points, ground, sizeof ( ground ) );
		outline.count = 5;
		outline.closed = false;

	}

	if ( !id ) {

		id = journal_create ( *at.doc );

		if ( !journal_set ( *at.doc, id, "name.value", open ? "\"Ground\"" : "\"Outline\"" ) || !journal_set ( *at.doc, id, "position_2d.value", "0 0" ) )
			return false;

	}

	if ( !journal_set ( *at.doc, id, "collider_2d.shape", "3" ) || !contouring_write ( *at.doc, id, outline ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( open ? "a line of ground, which holds what is on its left as it is drawn" : "a square to shape in the 2D scene view" );

	return true;

}

bool workshop::contouring_point ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = rigging_entity ( at, given, "id", id, out );
	lathe::outline_2d outline;

	if ( !one.valid ( ) )
		return false;

	if ( !contouring_read ( *at.doc->in, one, outline ) ) {

		out.message = stock::text ( "the entity has no 2D outline" );

		return false;

	}

	bool inserts = stock::equal ( given.get ( "edit" ), "insert" );
	bool removes = stock::equal ( given.get ( "edit" ), "remove" );
	int32_t count = static_cast < int32_t > ( outline.count );
	int32_t least = outline.closed ? CONTOURING_LEAST + 1 : CONTOURING_LEAST;
	double index = rigging_number ( given, "index", static_cast < double > ( inserts ? count : count - 1 ) );

	if ( index < 0.0 || index > static_cast < double > ( inserts ? count : count - 1 ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the outline has points 0 to " ).number ( count - 1 ).get ( ) );

		return false;

	}

	if ( ( inserts && count >= LATHE_OUTLINE_POINTS ) || ( removes && count <= least ) ) {

		out.message = stock::text ( stock::writer ( ).add ( inserts ? "an outline holds at most " : "this outline needs at least " ).number ( inserts ? LATHE_OUTLINE_POINTS : least ).add ( " points" ).get ( ) );

		return false;

	}

	int32_t which = static_cast < int32_t > ( index );

	if ( removes ) {

		contouring_remove ( outline, which );

	} else {

		if ( inserts )
			contouring_insert ( outline, which, contouring_between ( outline, which ) );

		lathe::vector2& point = outline.points [ which ];

		point.x = static_cast < float > ( rigging_number ( given, "x", static_cast < double > ( point.x ) ) );
		point.y = static_cast < float > ( rigging_number ( given, "y", static_cast < double > ( point.y ) ) );

	}

	if ( !contouring_write ( *at.doc, id, outline ) )
		return false;

	out.value = stock::text ( stock::writer ( ).number ( which ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( inserts ? "added point " : removes ? "removed point " : "moved point " ).number ( which ).get ( ) );

	return true;

}

bool workshop::contouring_ribbon ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = rigging_entity ( at, given, "id", id, out );
	const char* edge = given.get ( "edge" );
	const char* fill = given.get ( "fill" );
	lathe::outline_2d outline;

	if ( !one.valid ( ) )
		return false;

	if ( !contouring_read ( *at.doc->in, one, outline ) ) {

		out.message = stock::text ( "the entity has no 2D outline; outline_add makes one" );

		return false;

	}

	if ( ( !edge || !edge [ 0 ] ) && ( !fill || !fill [ 0 ] ) ) {

		out.message = stock::text ( "name a picture for the edge, the fill or both" );

		return false;

	}

	entity_filler made ( *at.doc, id );

	made.text ( "ribbon_2d.edge", stock::text ( edge ? edge : "" ) ).text ( "ribbon_2d.fill", stock::text ( fill ? fill : "" ) );

	const char* fields [ 3 ] = { "width", "length", "tile" };

	for ( const char* field : fields )
		if ( given.get ( field ) )
			made.real ( stock::writer ( ).add ( "ribbon_2d." ).add ( field ).get ( ), rigging_number ( given, field, 1.0 ) );

	if ( !made.fine )
		out.message = at.doc->problem;

	return made.fine;

}

bool workshop::contouring_load ( const stock::text& root, const char* picture, image::picture& out ) {

	stock::list < uint8_t > bytes;
	image::picture read;
	stock::text file;
	stock::text part;
	stock::text why;

	image::decoding_split ( stock::text ( picture ), file, part );

	return !file.empty ( ) && os::file_load ( stock::path_join ( root, file ), bytes ) == os::file_error::NONE && image::decoding_read ( bytes.data ( ), bytes.count ( ), part.get ( ), read, why ) && image::convert ( read, image::layout::RGBA8, out );

}

bool workshop::contouring_trace ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = rigging_entity ( at, given, "id", id, out );
	const world::world& in = *at.doc->in;
	lathe::sprite_2d sprite;
	lathe::collider_2d collider;
	lathe::outline_2d outline;
	world::store_handle handle;
	image::picture plain;
	image::silhouette_window window;
	stock::list < stock::vector2 > traced;
	stock::list < stock::vector2 > fitted;

	auto refuse = [ & ] ( const char* reason ) {

		out.message = stock::text ( reason );

		return false;

	};

	if ( !one.valid ( ) )
		return false;

	if ( !world::world_has ( in, one, in.types.sprite_2d ) )
		return refuse ( "the entity has no 2D sprite" );

	stock::bytes_copy ( &sprite, world::world_read ( in, one, in.types.sprite_2d ), sizeof ( sprite ) );
	stock::bytes_copy ( &handle, &sprite.picture, sizeof ( handle ) );

	if ( !contouring_load ( browsing_root ( *at.game ), world::store_text ( in.data, handle ), plain ) )
		return refuse ( "the sprite's picture cannot be read" );

	int32_t columns = static_cast < int32_t > ( stock::clamp < uint32_t > ( sprite.columns, 1u, TYPES_SPRITE_SHEET_MOST ) );
	int32_t rows = static_cast < int32_t > ( stock::clamp < uint32_t > ( sprite.rows, 1u, TYPES_SPRITE_SHEET_MOST ) );
	int32_t frame = static_cast < int32_t > ( sprite.frame % static_cast < uint32_t > ( columns * rows ) );

	window.width = plain.width / columns;
	window.height = plain.height / rows;
	window.x = frame % columns * window.width;
	window.y = frame / columns * window.height;

	if ( !image::silhouette_trace ( plain, window, traced ) )
		return refuse ( "nothing in the sprite is at least half opaque" );

	if ( !contouring_fit ( traced, static_cast < float > ( rigging_number ( given, "tolerance", 1.5 ) ), static_cast < float > ( stock::max ( window.width, window.height ) ), fitted ) )
		return refuse ( "the sprite is too thin for an outline around it" );

	if ( const uint8_t* cell = world::world_read ( in, one, in.types.collider_2d ) )
		stock::bytes_copy ( &collider, cell, sizeof ( collider ) );

	stock::bytes_zero ( outline.points, sizeof ( outline.points ) );
	outline.count = static_cast < uint32_t > ( fitted.count ( ) );

	for ( int32_t i = 0; i < fitted.count ( ); i++ ) {

		float across = fitted [ i ].x / static_cast < float > ( window.width );
		float up = 1.0f - fitted [ i ].y / static_cast < float > ( window.height );

		if ( sprite.flip_x )
			across = 1.0f - across;

		if ( sprite.flip_y )
			up = 1.0f - up;

		outline.points [ i ] = { ( across - sprite.pivot.x ) * stock::abs ( sprite.size.x ) - collider.center.x, ( up - sprite.pivot.y ) * stock::abs ( sprite.size.y ) - collider.center.y };

	}

	if ( !journal_set ( *at.doc, id, "collider_2d.shape", "3" ) || !contouring_write ( *at.doc, id, outline ) )
		return false;

	out.value = stock::text ( stock::writer ( ).number ( fitted.count ( ) ).get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "traced the sprite with " ).number ( fitted.count ( ) ).add ( " points" ).get ( ) );

	return true;

}