#include "physics/mingling/mingling.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"

bool physics::mingling_meets ( const space_settings& settings, const soft_mate& a, const soft_mate& b ) {

	bool strands = a.form->hair.points > 0 || b.form->hair.points > 0;
	bool layers = ( settings.layers [ a.rule->layer ] >> b.rule->layer & 1u ) && ( settings.layers [ b.rule->layer ] >> a.rule->layer & 1u );

	return !strands && !( a.flow && b.flow ) && layers && a.rule->collide && b.rule->collide && a.rule->frame == b.rule->frame && bounds_overlap ( a.box, b.box );

}

float physics::mingling_lightest ( const soft_mate& of ) {

	return of.pins && !of.pins->empty ( ) ? MINGLING_LIGHTEST_HELD : MINGLING_LIGHTEST;

}

float physics::mingling_room ( const soft_mate& of ) {

	return of.flow ? of.rule->thickness : of.rule->thickness * 0.5f;

}

void physics::mingling_solve ( const space& in, const stock::list < zone >& zones, const stock::list < soft_mate >& mates, float step, jobs::pool* workers ) {

	stock::list < mingle_meeting > meetings;
	stock::list < mingle_skin > skins;
	float rate = 0.0f;
	bool awake = false;

	for ( const soft_mate& mate : mates ) {

		bool there = true;

		if ( mate.flow )
			there = flowing_open ( *mate.state, *mate.flowing );
		else
			softness_open ( *mate.state, *mate.run );

		rate = stock::max ( rate, mate.rule->rate );
		awake = awake || ( there && !softness_asleep ( in, *mate.state, *mate.pins, *mate.rule ) );

	}

	if ( !awake )
		return;

	skins.resize ( mates.count ( ) );

	for ( int32_t i = 0; i < mates.count ( ) && mates.count ( ) > 1; i++ )
		mingling_wrap ( mates [ i ], skins [ i ] );

	for ( int32_t a = 0; a < mates.count ( ); a++ ) {

		for ( int32_t b = 0; b < mates.count ( ); b++ ) {

			if ( a == b || mates [ b ].flow || !mingling_meets ( in.settings, mates [ a ], mates [ b ] ) )
				continue;

			mingle_meeting& made = meetings.emplace ( );

			made.one = a;
			made.other = b;
			made.push_most = in.settings.push_most;
			mingling_gather ( mates [ a ], skins [ a ], mates [ b ], skins [ b ], step, made );

		}

	}

	for ( const soft_mate& mate : mates ) {

		if ( mate.flow )
			flowing_ready ( in, *mate.flow, zones, *mate.state, step, rate, *mate.flowing );
		else
			softness_ready ( in, *mate.form, *mate.rule, zones, *mate.pins, *mate.state, step, rate, *mate.run );

	}

	for ( int32_t slice = 1; slice <= mates [ 0 ].run->slices; slice++ ) {

		for ( const soft_mate& mate : mates ) {

			if ( mate.flow )
				flowing_slide ( in, *mate.flow, *mate.state, workers, *mate.flowing, slice );
			else
				softness_slide ( in, *mate.form, *mate.rule, *mate.state, *mate.run, slice );

		}

		for ( const mingle_meeting& meeting : meetings )
			mingling_part ( mates, skins, meeting );

		for ( int32_t i = 0; i < meetings.count ( ) && slice == mates [ 0 ].run->slices; i++ )
			mingling_return ( mates, skins, meetings [ i ] );

		for ( const soft_mate& mate : mates ) {

			if ( mate.flow )
				flowing_speed ( *mate.flow, *mate.state, workers, *mate.flowing );
			else
				softness_speed ( *mate.state, *mate.run );

		}

	}

	for ( const soft_mate& mate : mates ) {

		if ( mate.flow )
			flowing_keep ( in.settings, *mate.state, *mate.flowing, step );
		else
			softness_keep ( in.settings, *mate.state, *mate.run, step );

	}

}

void physics::mingling_wrap ( const soft_mate& of, mingle_skin& out ) {

	const soft_form& form = *of.form;

	if ( form.touches.empty ( ) ) {

		out.faces = form.faces;
		out.touches.points = of.state->points;

		for ( int32_t i = 0; i < of.state->points.count ( ); i++ )
			out.spots.emplace ( ).points [ 0 ] = i;

		mingling_join ( out );

		return;

	}

	out.spots = form.look.spots;
	out.first = out.spots.count ( );
	out.spots.add ( form.touches.data ( ), form.touches.count ( ) );

	for ( int32_t i = 0; i + 2 < form.look.corners.count ( ); i += 3 )
		out.faces.push ( { { form.look.corners [ i ], form.look.corners [ i + 1 ], form.look.corners [ i + 2 ] } } );

	for ( const soft_spot& spot : form.touches )
		out.touches.points.push ( forms_spot ( spot, of.state->points ) );

}

void physics::mingling_join ( mingle_skin& of ) {

	stock::list < mingle_edge > edges;

	auto before = [ ] ( const mingle_edge& a, const mingle_edge& b ) {

		return a.ends [ 0 ] != b.ends [ 0 ] ? a.ends [ 0 ] < b.ends [ 0 ] : a.ends [ 1 ] < b.ends [ 1 ];

	};

	for ( int32_t i = 0; i < of.faces.count ( ) * 3; i++ ) {

		int32_t a = of.faces [ i / 3 ].points [ i % 3 ];
		int32_t b = of.faces [ i / 3 ].points [ ( i + 1 ) % 3 ];

		edges.push ( { { stock::min ( a, b ), stock::max ( a, b ) }, i } );

	}

	stock::sort_stable ( edges, before );
	of.sides.fill ( edges.count ( ), -1 );

	for ( int32_t i = 1; i < edges.count ( ); i++ ) {

		if ( before ( edges [ i - 1 ], edges [ i ] ) )
			continue;

		of.sides [ edges [ i - 1 ].side ] = edges [ i ].side / 3;
		of.sides [ edges [ i ].side ] = edges [ i - 1 ].side / 3;

	}

}

float physics::mingling_farthest ( const bounds& of, stock::vector3 from ) {

	stock::vector3 below = from - of.least;
	stock::vector3 above = of.most - from;

	return stock::length ( stock::vector3 { stock::max ( below.x, above.x ), stock::max ( below.y, above.y ), stock::max ( below.z, above.z ) } );

}

void physics::mingling_gather ( const soft_mate& one, const mingle_skin& points, const soft_mate& other, const mingle_skin& faces, float step, mingle_meeting& out ) {

	bool solid = !other.form->cells.empty ( );
	fold_cells cells;
	stock::list < mingle_near > nearest;
	stock::list < stock::vector3 > corners;
	stock::list < stock::vector3 > speeds;
	stock::list < stock::vector3 > speeds_below;
	bounds speeds_box;
	float longest = 0.0f;
	float widest = 0.0f;

	out.shift = one.state->from - other.state->from;
	out.thickness = mingling_room ( one ) + mingling_room ( other );
	out.friction = stock::sqrt ( one.rule->friction * other.rule->friction );

	for ( int32_t i = 0; i < points.touches.points.count ( ); i++ ) {

		speeds.push ( forms_spot ( points.spots [ points.first + i ], one.state->velocities ) * step );
		speeds_box = bounds_add ( speeds_box, speeds [ i ] );

	}

	for ( const soft_face& face : faces.faces ) {

		for ( int32_t corner : face.points ) {

			corners.push ( forms_spot ( faces.spots [ corner ], other.state->points ) );
			speeds_below.push ( forms_spot ( faces.spots [ corner ], other.state->velocities ) * step );

		}

	}

	for ( int32_t i = 0; i < corners.count ( ); i++ )
		longest = stock::max ( longest, stock::length ( corners [ i ] - corners [ i % 3 == 2 ? i - 2 : i + 1 ] ) );

	for ( stock::vector3 speed : speeds_below )
		widest = stock::max ( widest, mingling_farthest ( speeds_box, speed ) );

	cells.size = stock::max ( longest, out.thickness * MINGLING_ROOM + widest );
	folding_sort ( points.touches, cells );
	nearest.resize ( points.touches.points.count ( ) );

	for ( int32_t f = 0; f < faces.faces.count ( ); f++ ) {

		const stock::vector3* moves = &speeds_below [ f * 3 ];
		stock::vector3 a = corners [ f * 3 ];
		stock::vector3 b = corners [ f * 3 + 1 ];
		stock::vector3 c = corners [ f * 3 + 2 ];
		stock::vector3 normal = stock::cross ( b - a, c - a );
		bounds box = bounds_add ( bounds_add ( bounds_around ( a - out.shift ), b - out.shift ), c - out.shift );
		float around = 0.0f;

		for ( int32_t k = 0; k < 3; k++ )
			around = stock::max ( around, mingling_farthest ( speeds_box, moves [ k ] ) );

		folding_each ( cells, points.touches, bounds_grow ( box, out.thickness * MINGLING_ROOM + around ), [ & ] ( int32_t point ) {

			stock::vector3 at = points.touches.points [ point ] + out.shift;
			fold_near near = folding_closest ( a, b, c, at );
			float far = stock::length ( at - near.point );
			float reach = 0.0f;

			for ( int32_t k = 0; k < 3; k++ )
				reach = stock::max ( reach, stock::length ( speeds [ point ] - moves [ k ] ) );

			reach += out.thickness * MINGLING_ROOM;

			if ( far > reach )
				return;

			stock::vector3 way = solid ? stock::vector3 ( ) : mingling_way ( faces, f, near, [ & ] ( int32_t corner ) { return other.state->points [ corner ]; } );
			bool behind = stock::length ( way ) > 0.0f ? stock::dot ( way, at - near.point ) < 0.0f : stock::dot ( normal, at - a ) < 0.0f;

			out.reach = stock::max ( out.reach, reach );

			if ( far < nearest [ point ].far || ( far == nearest [ point ].far && !behind ) )
				nearest [ point ] = { far, f, behind };

			if ( !solid )
				out.spots.push ( { points.first + point, f, folding_beside ( near ) ? 0.0f : behind ? -1.0f : 1.0f } );
			else if ( !behind )
				out.spots.push ( { points.first + point, f, 1.0f } );

		} );

	}

	for ( int32_t i = 0; i < nearest.count ( ) && solid; i++ )
		if ( nearest [ i ].behind )
			out.spots.push ( { points.first + i, nearest [ i ].which, 1.0f } );

	for ( fold_spot& spot : out.spots )
		if ( spot.side == 0.0f )
			spot.side = nearest [ spot.point - points.first ].behind ? -1.0f : 1.0f;

}

void physics::mingling_part ( const stock::list < soft_mate >& mates, const stock::list < mingle_skin >& skins, const mingle_meeting& meeting ) {

	soft_run& one = *mates [ meeting.one ].run;
	soft_run& other = *mates [ meeting.other ].run;
	const mingle_skin& points = skins [ meeting.one ];
	const mingle_skin& faces = skins [ meeting.other ];

	float lightest = mingling_lightest ( mates [ meeting.one ] );
	float lightest_below = mingling_lightest ( mates [ meeting.other ] );

	for ( const fold_spot& spot : meeting.spots ) {

		const soft_spot& touch = points.spots [ spot.point ];
		const int32_t* corners = faces.faces [ spot.face ].points;
		stock::vector3 at = mingling_at ( touch, one.points ) + meeting.shift;
		stock::vector3 held [ 3 ];

		for ( int32_t c = 0; c < 3; c++ )
			held [ c ] = mingling_at ( faces.spots [ corners [ c ] ], other.points );

		fold_near near = folding_closest ( held [ 0 ], held [ 1 ], held [ 2 ], at );
		stock::vector3 across = stock::cross ( held [ 1 ] - held [ 0 ], held [ 2 ] - held [ 0 ] ) * spot.side;
		stock::vector3 away = at - near.point;
		float far = stock::length ( away );
		bool above = far > FRAMES_TINY && ( folding_beside ( near ) || stock::dot ( away, across ) > 0.0f );

		if ( ( above && far >= meeting.thickness ) || !( stock::length ( across ) > FRAMES_TINY ) )
			continue;

		mingle_grip grip;
		mingle_grip under;

		mingling_grip ( touch, 1.0f, grip );

		for ( int32_t c = 0; c < 3; c++ )
			mingling_grip ( faces.spots [ corners [ c ] ], near.shares [ c ], under );

		float light = mingling_light ( grip, one.points );
		float below = mingling_light ( under, other.points );
		float part = below > 0.0f ? stock::min ( light, below * lightest ) / stock::max ( light, SOFTNESS_TINY ) : 1.0f;
		float part_below = light > 0.0f ? stock::min ( below, light * lightest_below ) / stock::max ( below, SOFTNESS_TINY ) : 1.0f;
		float whole = light * part + below * part_below;

		if ( !( whole > 0.0f ) )
			continue;

		stock::vector3 way = above ? away / far : stock::normalize ( across );
		stock::vector3 slid = at - meeting.shift - mingling_at ( touch, one.start );

		for ( int32_t c = 0; c < 3; c++ )
			slid = slid - ( held [ c ] - mingling_at ( faces.spots [ corners [ c ] ], other.start ) ) * near.shares [ c ];

		float closing = -stock::dot ( slid, way );
		float deep = stock::min ( above ? meeting.thickness - far : meeting.thickness, closing + meeting.push_most * one.slice );

		if ( deep <= 0.0f )
			continue;

		slid = slid + way * closing;

		stock::vector3 change = ( way * deep - slid * stock::min ( meeting.friction * deep / stock::max ( stock::length ( slid ), FRAMES_TINY ), 1.0f ) ) / whole;

		mingling_push ( grip, change * part, one.points );
		mingling_push ( under, change * -part_below, other.points );

	}

}

void physics::mingling_return ( const stock::list < soft_mate >& mates, const stock::list < mingle_skin >& skins, const mingle_meeting& meeting ) {

	soft_run& one = *mates [ meeting.one ].run;
	const soft_run& other = *mates [ meeting.other ].run;
	const mingle_skin& faces = skins [ meeting.other ];
	stock::list < mingle_near > nearest;

	if ( !mates [ meeting.one ].form->cells.empty ( ) || !mates [ meeting.other ].form->cells.empty ( ) )
		return;

	auto closest = [ & ] ( const fold_spot& spot ) {

		const int32_t* corners = faces.faces [ spot.face ].points;

		return folding_closest ( other.points [ corners [ 0 ] ].at, other.points [ corners [ 1 ] ].at, other.points [ corners [ 2 ] ].at, one.points [ spot.point ].at + meeting.shift );

	};

	nearest.resize ( one.points.count ( ) );

	for ( int32_t i = 0; i < meeting.spots.count ( ); i++ ) {

		const fold_spot& spot = meeting.spots [ i ];
		float far = stock::length ( one.points [ spot.point ].at + meeting.shift - closest ( spot ).point );

		if ( far < nearest [ spot.point ].far )
			nearest [ spot.point ] = { far, i, false };

	}

	for ( const mingle_near& found : nearest ) {

		if ( found.which < 0 || found.far > meeting.reach )
			continue;

		const fold_spot& spot = meeting.spots [ found.which ];
		soft_point& point = one.points [ spot.point ];
		fold_near near = closest ( spot );
		stock::vector3 across = mingling_way ( faces, spot.face, near, [ & ] ( int32_t corner ) { return other.points [ corner ].at; } ) * spot.side;

		if ( !( point.light > 0.0f ) || !( stock::length ( across ) > 0.0f ) || stock::dot ( point.at + meeting.shift - near.point, across ) >= 0.0f )
			continue;

		stock::vector3 back = stock::normalize ( across ) * ( found.far + meeting.thickness * MINGLING_BACK );

		point.at = point.at + back;
		one.start [ spot.point ].at = one.start [ spot.point ].at + back;

	}

}

stock::vector3 physics::mingling_at ( const soft_spot& of, const stock::list < soft_point >& points ) {

	stock::vector3 at = points [ of.points [ 0 ] ].at * of.shares [ 0 ];

	for ( int32_t c = 1; c < 4; c++ )
		if ( of.shares [ c ] != 0.0f )
			at = at + points [ of.points [ c ] ].at * of.shares [ c ];

	return at;

}

void physics::mingling_grip ( const soft_spot& of, float share, mingle_grip& out ) {

	for ( int32_t c = 0; c < 4; c++ ) {

		int32_t at = 0;

		if ( of.shares [ c ] * share == 0.0f )
			continue;

		while ( at < out.count && out.holds [ at ].point != of.points [ c ] )
			at++;

		if ( at == out.count )
			out.holds [ out.count++ ].point = of.points [ c ];

		out.holds [ at ].share += of.shares [ c ] * share;

	}

}

float physics::mingling_light ( const mingle_grip& of, const stock::list < soft_point >& points ) {

	float light = 0.0f;

	for ( int32_t i = 0; i < of.count; i++ )
		light += points [ of.holds [ i ].point ].light * of.holds [ i ].share * of.holds [ i ].share;

	return light;

}

void physics::mingling_push ( const mingle_grip& of, stock::vector3 change, stock::list < soft_point >& points ) {

	for ( int32_t i = 0; i < of.count; i++ ) {

		soft_point& point = points [ of.holds [ i ].point ];

		point.at = point.at + change * ( point.light * of.holds [ i ].share );

	}

}