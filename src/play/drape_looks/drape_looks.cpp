#include "play/drape_looks/drape_looks.h"
#include "play/framing/framing.h"
#include "gpu/formats/formats.h"
#include "play/bodies/bodies.h"
#include "play/draping/draping.h"
#include "play/enclosing/enclosing.h"
#include "play/hair_looks/hair_looks.h"
#include "play/moving/moving.h"
#include "physics/soft/weaving/weaving.h"
#include "world/cells/cells.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"

void play::drape_looks_gather ( const world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	stock::list < world::entity > found;
	stock::list < drape > all;

	draping_gather ( in, found );

	if ( !found.empty ( ) )
		draping_read ( in, all );

	for ( world::entity one : found ) {

		drape_soft what;
		forming_cloth cloth;
		stock::list < stock::vector3 > points;
		stock::vector3 block;
		graphics::mesh_item item;
		graphics::mesh_sheet sheet;

		if ( !framing_shown ( in, one, sees ) || !draping_shown ( in, one, all, cloth, points, block ) )
			continue;

		world::entity within = enclosing_of ( in, one );
		physics::pose place = physics::far_near ( draping_place ( in, within, one ), block );
		stock::vector3 from = place.position;

		draping_look_up ( in, one, what );

		if ( cloth.form.get ( )->hair.points > 0 )
			hair_looks_sheet ( *cloth.form.get ( ), points, from, place.rotation, what.material [ 0 ] != 0, sheet );
		else
			drape_looks_sheet ( *cloth.form.get ( ), points, from, sheet );

		item.sheet = stock::shared < graphics::mesh_sheet > ( stock::move ( sheet ), stock::memory_tag::RENDER );
		item.material = stock::name ( what.material );

		if ( item.material.empty ( ) ) {

			item.picture = stock::name ( what.picture );
			item.metal = what.metal;
			item.rough = what.rough;
			gpu::format_srgb_light ( &what.color.x, item.color );

		} else {

			item.metal = 1.0f;
			item.rough = 1.0f;

		}

		stock::matrix4 model = stock::transform_matrix ( enclosing_drawn ( in, within, physics::frames_whole ( from, block ), origin ) );

		stock::bytes_copy ( item.model, &model, 64 );
		out.push ( item );

	}

}

void play::drape_looks_sheet ( const physics::soft_form& form, const stock::list < stock::vector3 >& points, stock::vector3 from, graphics::mesh_sheet& out ) {

	stock::list < stock::vector3 > normals;
	stock::list < stock::vector3 > places;
	const physics::soft_look& look = form.look;
	int32_t spots = look.spots.count ( );
	bool thin = form.cells.empty ( );

	normals.resize ( spots );

	for ( const physics::soft_spot& spot : look.spots )
		places.push ( physics::forms_spot ( spot, points ) - from );

	for ( int32_t i = 0; i + 2 < look.corners.count ( ); i += 3 ) {

		stock::vector3 a = places [ look.corners [ i ] ];
		stock::vector3 across = stock::cross ( places [ look.corners [ i + 1 ] ] - a, places [ look.corners [ i + 2 ] ] - a );

		for ( int32_t c = 0; c < 3; c++ ) {

			stock::vector3& normal = normals [ look.welds [ look.corners [ i + c ] ] ];

			normal = normal + across;

		}

	}

	for ( float side = 1.0f; side >= ( thin ? -1.0f : 1.0f ); side -= 2.0f ) {

		for ( int32_t i = 0; i < spots; i++ ) {

			stock::vector3 normal = stock::normalize ( normals [ look.welds [ i ] ] ) * side;
			stock::vector3 at = thin ? places [ i ] + normal * DRAPE_LOOKS_SIDE : places [ i ];

			graphics::sheets_point ( out, &at.x, &normal.x, &look.pictures [ i ].x );

		}

	}

	for ( int32_t corner : look.corners )
		out.corners.push ( static_cast < uint32_t > ( corner ) );

	for ( int32_t i = look.corners.count ( ) - 1; i >= 0 && thin; i-- )
		out.corners.push ( static_cast < uint32_t > ( look.corners [ i ] + spots ) );

	graphics::sheets_seal ( out );

}

bool play::drape_looks_lines ( const world::world& in, world::entity one, stock::list < stock::vector3d >& out ) {

	stock::list < drape > all;
	stock::list < drape_pin > pins;
	stock::list < stock::vector3 > points;
	stock::vector3 block;
	forming_cloth cloth;

	out.clear ( );
	draping_pins ( in, pins );

	for ( const drape_pin& pin : pins ) {

		int32_t first = out.count ( );

		for ( int32_t axis = 0; axis < 3 && ( pin.key == bodies_key ( one ) || pin.cloth == one ); axis++ )
			bodies_ring ( { { }, pin.place.at.rotation }, { }, stock::max ( pin.radius, DRAPE_LOOKS_MARK ), axis, physics::frames_whole ( pin.place.at.position, pin.place.block ), out );

		enclosing_lines ( in, enclosing_of ( in, pin.cloth ), first, out );

	}

	int32_t first = out.count ( );

	if ( !draping_soft ( in, one ) )
		return !out.empty ( );

	draping_read ( in, all );

	if ( !draping_shown ( in, one, all, cloth, points, block ) )
		return !out.empty ( );

	stock::list < physics::weaving_edge > edges;
	drape_soft what;
	bool open = false;

	draping_look_up ( in, one, what );
	physics::weaving_edges ( *cloth.form.get ( ), edges );

	for ( const physics::weaving_edge& edge : edges )
		open = open || edge.far [ 1 ] < 0;

	for ( const physics::weaving_edge& edge : edges ) {

		if ( ( open && edge.far [ 1 ] >= 0 ) || out.count ( ) >= DRAPE_LOOKS_LINES_MOST )
			continue;

		out.push ( physics::frames_whole ( points [ edge.ends [ 0 ] ], block ) );
		out.push ( physics::frames_whole ( points [ edge.ends [ 1 ] ], block ) );

	}

	for ( int32_t i = 0; i < points.count ( ) && what.want.kind != soft_kind::HAIR && out.count ( ) < DRAPE_LOOKS_LINES_MOST; i++ )
		if ( draping_held ( what, cloth, i ) )
			bodies_ring ( { }, { }, DRAPE_LOOKS_MARK, 2, physics::frames_whole ( points [ i ], block ), out );

	if ( cloth.form.get ( )->hair.points > 0 )
		hair_looks_lines ( *cloth.form.get ( ), points, block, out );

	enclosing_lines ( in, enclosing_of ( in, one ), first, out );

	return true;

}

bool play::drape_looks_box ( const world::world& in, world::entity one, physics::bounds& out ) {

	stock::list < drape > all;
	stock::list < stock::vector3 > points;
	stock::vector3 block;
	forming_cloth cloth;

	out = physics::bounds ( );

	if ( !draping_soft ( in, one ) )
		return false;

	draping_read ( in, all );

	if ( !draping_shown ( in, one, all, cloth, points, block ) )
		return false;

	for ( stock::vector3 point : points )
		out = physics::bounds_add ( out, stock::rough ( enclosing_point ( in, enclosing_of ( in, one ), physics::frames_whole ( point, block ) ) ) );

	return true;

}