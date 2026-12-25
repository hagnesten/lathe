#include "physics/soft/tearing/tearing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

bool physics::tearing_run ( const soft_form& form, float strength, soft_state& of, soft_rips& rips ) {

	stock::list < tear_place > places;
	stock::list < uint8_t > used;
	int32_t made = 0;

	for ( int32_t i = 0; i < form.links.count ( ); i++ ) {

		const soft_link& link = form.links [ i ];
		float length = stock::length ( of.points [ link.points [ 1 ] ] - of.points [ link.points [ 0 ] ] );
		float over = ( length - link.rest ) / link.rest * link.firm - strength * link.strong;

		if ( over > 0.0f )
			places.push ( { i, over } );

	}

	if ( places.empty ( ) )
		return false;

	stock::sort_stable ( places, [ ] ( const tear_place& a, const tear_place& b ) {

		return a.over > b.over;

	} );

	used.resize ( form.rest.count ( ) );

	for ( int32_t i = 0; i < places.count ( ) && made < TEARING_MOST; i++ ) {

		const soft_link& link = form.links [ places [ i ].link ];
		stock::vector3 along = of.points [ link.points [ 1 ] ] - of.points [ link.points [ 0 ] ];

		if ( used [ link.points [ 0 ] ] || used [ link.points [ 1 ] ] || of.points.count ( ) >= FORMS_POINTS_MOST )
			continue;

		if ( !tearing_split ( form, link.points [ 0 ], along, of, rips ) && !tearing_split ( form, link.points [ 1 ], along, of, rips ) )
			continue;

		for ( const soft_face& face : form.faces )
			for ( int32_t near : link.points )
				if ( face.points [ 0 ] == near || face.points [ 1 ] == near || face.points [ 2 ] == near )
					for ( int32_t point : face.points )
						used [ point ] = 1;

		made++;

	}

	return made > 0;

}

bool physics::tearing_split ( const soft_form& form, int32_t point, stock::vector3 along, soft_state& of, soft_rips& rips ) {

	stock::list < int32_t > sides [ 2 ];

	for ( int32_t f = 0; f < form.faces.count ( ); f++ ) {

		const soft_face& face = form.faces [ f ];

		for ( int32_t c = 0; c < 3; c++ ) {

			if ( face.points [ c ] != point )
				continue;

			stock::vector3 across = of.points [ face.points [ ( c + 1 ) % 3 ] ] + of.points [ face.points [ ( c + 2 ) % 3 ] ] - of.points [ point ] * 2.0f;

			sides [ stock::dot ( across, along ) > 0.0f ? 1 : 0 ].push ( f * 3 + c );

		}

	}

	if ( sides [ 0 ].empty ( ) || sides [ 1 ].empty ( ) )
		return false;

	int32_t added = of.points.count ( );
	int32_t whole = added - rips.splits.count ( );

	rips.splits.push ( point < whole ? point : rips.splits [ point - whole ] );
	of.points.push ( stock::vector3 ( of.points [ point ] ) );
	of.before.push ( stock::vector3 ( of.before [ point ] ) );
	of.velocities.push ( stock::vector3 ( of.velocities [ point ] ) );

	for ( int32_t corner : sides [ 1 ] ) {

		int32_t at = 0;

		while ( at < rips.tears.count ( ) && rips.tears [ at ].corner != corner )
			at++;

		if ( at == rips.tears.count ( ) )
			rips.tears.push ( { corner, added } );
		else
			rips.tears [ at ].point = added;

	}

	return true;

}

void physics::tearing_apply ( const soft_form& whole, const soft_rips& rips, soft_form& out ) {

	stock::list < int32_t > shown;

	out = soft_form ( );
	out.rest = whole.rest;
	out.faces = whole.faces;
	out.look = whole.look;
	out.treats = whole.treats;
	out.anchored = whole.anchored;

	for ( int32_t from : rips.splits ) {

		out.rest.push ( stock::vector3 ( whole.rest [ from ] ) );

		if ( whole.treats.empty ( ) )
			continue;

		soft_treat treat = whole.treats [ from ];

		treat.held = soft_held::AS_SET;
		out.treats.push ( treat );

	}

	for ( const soft_tear& tear : rips.tears ) {

		int32_t old = whole.look.corners [ tear.corner ];
		int32_t at = whole.look.spots.count ( );

		out.faces [ tear.corner / 3 ].points [ tear.corner % 3 ] = tear.point;

		while ( at < out.look.spots.count ( ) && ( out.look.spots [ at ].points [ 0 ] != tear.point || shown [ at - whole.look.spots.count ( ) ] != old ) )
			at++;

		if ( at == out.look.spots.count ( ) ) {

			soft_spot spot;

			spot.points [ 0 ] = tear.point;
			out.look.spots.push ( spot );
			out.look.welds.push ( tear.point );
			out.look.pictures.push ( whole.look.pictures [ old ] );
			shown.push ( old );

		}

		out.look.corners [ tear.corner ] = at;

	}

}