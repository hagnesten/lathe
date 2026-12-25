#include "workshop/placeholding/placeholding.h"
#include "workshop/browsing/browsing.h"
#include "workshop/filling/filling.h"
#include "workshop/journal/journal.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const workshop::placeholder_shape workshop::placeholding_shapes [ ] = {
	{ .kind = "square", .title = "Square", .half = { 0.5f, 0.5f } },
	{ .kind = "rounded", .title = "Rounded square", .half = { 0.5f, 0.5f }, .round = 0.2f },
	{ .kind = "circle", .title = "Circle", .half = { 0.5f, 0.5f }, .round = 0.5f },
	{ .kind = "capsule", .title = "Capsule", .half = { 0.25f, 0.5f }, .round = 0.25f },
	{ .kind = "triangle", .title = "Triangle", .corners = 3, .turn = 90.0f },
	{ .kind = "diamond", .title = "Diamond", .corners = 4, .turn = 90.0f },
	{ .kind = "hexagon", .title = "Hexagon", .corners = 6 },
	{ .kind = "star", .title = "Star", .corners = 5, .turn = 90.0f, .inner = 0.45f }
};

constinit const int32_t workshop::placeholding_count = static_cast < int32_t > ( sizeof ( placeholding_shapes ) / sizeof ( placeholder_shape ) );

void workshop::placeholding_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "entity_create_placeholder",
			.title = "Create placeholder sprite",
			.description = "Makes a 2D sprite with a plain white shape to stand in until the art is ready. The shape is a picture in the game's placeholders folder, made the first time and used again after that, so painting over that one file changes every sprite that shows it. The sprite is selected and is one step.",
			.menu = "Entity/2D tools/Placeholder sprite",
			.keywords = "placeholder stand in temporary prototype sprite picture square rounded circle capsule triangle diamond hexagon star 2d add new",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = placeholding_make,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "The shape", .required = true, .choices = "square rounded circle capsule triangle diamond hexagon star" },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
				{ .name = "pixels", .kind = argument_kind::WHOLE, .tip = "The picture's width and height", .fallback = "256", .least = PLACEHOLDING_LEAST, .most = PLACEHOLDING_MOST },
				{ .name = "parent", .kind = argument_kind::ENTITY, .tip = "The entity to make it under, as @id; none for the top", .fallback = "none" }
			}
		}
	};

	actions_rows ( registry, rows );

}

const workshop::placeholder_shape* workshop::placeholding_find ( const char* kind ) {

	for ( int32_t i = 0; i < placeholding_count; i++ )
		if ( stock::equal ( kind, placeholding_shapes [ i ].kind ) )
			return &placeholding_shapes [ i ];

	return nullptr;

}

void workshop::placeholding_corners ( const placeholder_shape& shape, stock::list < stock::vector2 >& out ) {

	int32_t count = shape.inner < 1.0f ? shape.corners * 2 : shape.corners;
	stock::vector2 low = { 1.0f, 1.0f };
	stock::vector2 high = { -1.0f, -1.0f };

	out.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		float angle = ( shape.turn / 180.0f + 2.0f * static_cast < float > ( i ) / static_cast < float > ( count ) ) * stock::pi_float;
		float reach = shape.inner < 1.0f && ( i & 1 ) != 0 ? shape.inner : 1.0f;
		stock::vector2 corner = { stock::cos ( angle ) * reach, stock::sin ( angle ) * reach };

		low = { stock::min ( low.x, corner.x ), stock::min ( low.y, corner.y ) };
		high = { stock::max ( high.x, corner.x ), stock::max ( high.y, corner.y ) };
		out.push ( corner );

	}

	float grow = 1.0f / stock::max ( high.x - low.x, high.y - low.y );

	for ( stock::vector2& corner : out )
		corner = ( corner - ( low + high ) * 0.5f ) * grow;

}

float workshop::placeholding_away ( const placeholder_shape& shape, const stock::list < stock::vector2 >& corners, stock::vector2 at ) {

	if ( corners.empty ( ) ) {

		float x = stock::abs ( at.x ) - shape.half.x + shape.round;
		float y = stock::abs ( at.y ) - shape.half.y + shape.round;

		return stock::length ( stock::vector2 { stock::max ( x, 0.0f ), stock::max ( y, 0.0f ) } ) + stock::min ( stock::max ( x, y ), 0.0f ) - shape.round;

	}

	float nearest = 4.0f;
	bool inside = false;

	for ( int32_t i = 0; i < corners.count ( ); i++ ) {

		stock::vector2 from = corners [ i ];
		stock::vector2 to = corners [ ( i + 1 ) % corners.count ( ) ];
		stock::vector2 side = to - from;
		stock::vector2 toward = at - from;
		float along = stock::saturate ( stock::dot ( toward, side ) / stock::dot ( side, side ) );

		nearest = stock::min ( nearest, stock::length ( toward - side * along ) );

		if ( ( from.y > at.y ) != ( to.y > at.y ) && at.x < from.x + side.x * ( at.y - from.y ) / side.y )
			inside = !inside;

	}

	return inside ? -nearest : nearest;

}

bool workshop::placeholding_draw ( const placeholder_shape& shape, int32_t pixels, image::picture& out ) {

	stock::list < stock::vector2 > corners;

	if ( !out.create ( pixels, pixels, image::layout::RGBA8 ) )
		return false;

	if ( shape.corners > 0 )
		placeholding_corners ( shape, corners );

	for ( int32_t y = 0; y < pixels; y++ ) {

		for ( int32_t x = 0; x < pixels; x++ ) {

			uint8_t* pixel = out.pixels + ( static_cast < int64_t > ( y ) * pixels + x ) * 4;
			stock::vector2 at = { ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( pixels ) - 0.5f, 0.5f - ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( pixels ) };
			float covered = stock::saturate ( 0.5f - placeholding_away ( shape, corners, at ) * static_cast < float > ( pixels ) );

			pixel [ 0 ] = 255;
			pixel [ 1 ] = 255;
			pixel [ 2 ] = 255;
			pixel [ 3 ] = static_cast < uint8_t > ( covered * 255.0f + 0.5f );

		}

	}

	return true;

}

bool workshop::placeholding_make ( action_context& at, const action_values& given, action_result& out ) {

	const placeholder_shape* shape = placeholding_find ( given.get ( "kind" ) );
	const char* x = given.get ( "x" );
	const char* y = given.get ( "y" );
	const char* asked = given.get ( "pixels" );
	uint64_t parent = actions_id ( given.get ( "parent" ) );
	int32_t size = PLACEHOLDING_PIXELS;
	stock::writer named;

	if ( asked && asked [ 0 ] )
		stock::scan_number ( asked, stock::length ( asked ), size );

	named.add ( PLACEHOLDING_FOLDER ).letter ( '/' ).add ( shape->kind );

	if ( size != PLACEHOLDING_PIXELS )
		named.letter ( '-' ).number ( size );

	stock::text path = named.add ( ".png" ).take ( );
	stock::text file = stock::path_join ( browsing_root ( *at.game ), path );
	bool made = !os::file_exists ( file );

	if ( made ) {

		image::picture drawn;
		stock::list < uint8_t > bytes;

		os::folder_create ( stock::path_parent ( file ) );

		if ( !placeholding_draw ( *shape, size, drawn ) || !image::png_write ( drawn, bytes ) || os::file_save ( file, bytes ) != os::file_error::NONE ) {

			out.message = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

			return false;

		}

	}

	uint64_t id = journal_create ( *at.doc );
	stock::writer place;

	place.add ( x && x [ 0 ] ? x : "0" ).letter ( ' ' ).add ( y && y [ 0 ] ? y : "0" ).add ( " 0" );

	entity_filler filled ( *at.doc, id );

	filled.text ( "name.value", stock::text ( shape->title ) ).set ( "position.value", place.get ( ) );
	filled.text ( "sprite_2d.picture", path ).set ( "sprite_2d.color", "1 1 1 1" ).set ( "sprite_2d.smooth", "true" );

	if ( !filled.fine || ( parent && !journal_move ( *at.doc, id, parent, 0 ) ) )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::writer ( ).add ( made ? "made " : "used " ).add ( path ).take ( );

	return true;

}