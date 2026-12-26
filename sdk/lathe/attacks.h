#pragma once

#include "basics.h"
#include "math.h"
#include "engine.h"
#include "links.h"
#include "powers.h"
#include "rays.h"

#define LATHE_ATTACK_FOUND 128
#define LATHE_ATTACK_CLOSE 0.01f

namespace lathe {

	struct attack_target {

		entity who;
		vector3 point;
		vector3 normal;
		float distance = 0.0f;
		float score = 0.0f;
		uint32_t surface = 0;

	};

	struct attack_everyone {

		bool operator ( ) ( entity ) const {

			return true;

		}

	};

	struct attack_unscored {

		float operator ( ) ( entity ) const {

			return 0.0f;

		}

	};

	struct attack_place {

		bool flat = false;
		vector3 from;
		quaternion turn;
		vector3 forward;
		float angle = 0.0f;
		entity by;

	};

	inline bool attack_before ( uint32_t order, float front, const attack_target& a, float other_front, const attack_target& b ) {

		if ( order == ATTACK_FRONT && front != other_front )
			return front > other_front;

		if ( order == ATTACK_LEAST && a.score != b.score )
			return a.score < b.score;

		if ( order == ATTACK_MOST && a.score != b.score )
			return a.score > b.score;

		if ( order == ATTACK_FARTHEST && a.distance != b.distance )
			return a.distance > b.distance;

		return a.distance < b.distance;

	}

	inline int32_t attack_touched ( const rays& sight, const attack_rule& rule, const attack_place& at, hit* hits, int32_t most ) {

		vector3 middle = at.from + at.forward * rule.ahead;

		if ( at.flat ) {

			collider_2d shape;

			shape.shape = rule.shape == ATTACK_BOX ? COLLIDER_2D_BOX : COLLIDER_2D_CIRCLE;
			shape.radius = rule.reach;
			shape.size = { rule.reach, rule.wide };
			middle = rule.shape == ATTACK_BOX ? middle + at.forward * ( rule.reach * 0.5f ) : middle;

			return sight.touching_2d ( shape, { middle.x, middle.y }, at.angle, hits, most, rule.layers, at.by );

		}

		collider_3d shape;

		shape.shape = rule.shape == ATTACK_BOX ? COLLIDER_BOX : rule.shape == ATTACK_BALL ? COLLIDER_SPHERE : COLLIDER_CYLINDER;
		shape.radius = rule.reach;
		shape.height = rule.tall;
		shape.size = { rule.wide, rule.tall, rule.reach };
		middle = rule.shape == ATTACK_BOX ? middle + at.forward * ( rule.reach * 0.5f ) : middle;

		return sight.touching_3d ( shape, middle, rule.shape == ATTACK_BOX ? at.turn : quaternion ( ), hits, most, rule.layers, at.by );

	}

	inline bool attack_cast ( const rays& sight, const attack_place& at, vector3 way, float distance, hit& out, uint32_t layers ) {

		if ( at.flat )
			return sight.cast_2d ( { at.from.x, at.from.y }, { way.x, way.y }, distance, out, layers, at.by );

		return sight.cast_3d ( at.from, way, distance, out, layers, at.by );

	}

	inline float attack_front ( const attack_place& at, vector3 toward ) {

		vector3 ahead = at.forward;

		if ( !at.flat ) {

			ahead.y = 0.0f;
			toward.y = 0.0f;

		}

		float size = ahead.length ( ) * toward.length ( );

		return size > LATHE_ATTACK_CLOSE * LATHE_ATTACK_CLOSE ? ahead.dot ( toward ) / size : 1.0f;

	}

	template < typename keeper, typename scorer >
	int32_t attack_pick ( const rays& sight, const attack_rule& rule, const attack_place& at, attack_target* out, int32_t most, const keeper& keep, const scorer& score ) {

		float fronts [ LATHE_ATTACK_FOUND ];
		attack_target found [ LATHE_ATTACK_FOUND ];
		int32_t count = 0;
		int32_t wanted = rule.most < most ? rule.most : most;

		wanted = wanted < LATHE_ATTACK_FOUND ? wanted : LATHE_ATTACK_FOUND;

		auto take = [ & ] ( attack_target one, float front ) {

			int32_t place = count;

			for ( int32_t i = 0; i < count; i++ )
				if ( found [ i ].who == one.who )
					return;

			one.score = score ( one.who );

			while ( place > 0 && attack_before ( rule.order, front, one, fronts [ place - 1 ], found [ place - 1 ] ) )
				place--;

			if ( place >= wanted )
				return;

			count = count < wanted ? count + 1 : count;

			for ( int32_t i = count - 1; i > place; i-- ) {

				found [ i ] = found [ i - 1 ];
				fronts [ i ] = fronts [ i - 1 ];

			}

			found [ place ] = one;
			fronts [ place ] = front;

		};

		if ( wanted <= 0 || !( rule.reach > 0.0f ) )
			return 0;

		if ( rule.shape == ATTACK_LINE ) {

			passage through [ LATHE_ATTACK_FOUND ];
			hit wall;
			float reach = rule.hides != 0 && attack_cast ( sight, at, at.forward, rule.reach, wall, rule.hides ) ? wall.distance + LATHE_ATTACK_CLOSE : rule.reach;
			int32_t met = at.flat ? sight.through_2d ( { at.from.x, at.from.y }, { at.forward.x, at.forward.y }, reach, through, LATHE_ATTACK_FOUND, rule.layers, at.by ) : sight.through_3d ( at.from, at.forward, reach, through, LATHE_ATTACK_FOUND, rule.layers, at.by );

			for ( int32_t i = 0; i < met && i < LATHE_ATTACK_FOUND; i++ )
				if ( through [ i ].from <= reach && keep ( through [ i ].what ) )
					take ( { through [ i ].what, through [ i ].enter, through [ i ].enter_normal, through [ i ].from, 0.0f, through [ i ].surface }, 1.0f );

		} else {

			hit touched [ LATHE_ATTACK_FOUND ];
			int32_t met = attack_touched ( sight, rule, at, touched, LATHE_ATTACK_FOUND );
			float edge = rule.wide >= 360.0f ? -2.0f : cos ( ( rule.wide > 0.0f ? rule.wide : 0.0f ) * 0.00872664626f );

			for ( int32_t i = 0; i < met && i < LATHE_ATTACK_FOUND; i++ ) {

				attack_target one;
				placed where;

				one.who = touched [ i ].what;
				one.surface = touched [ i ].surface;

				if ( one.who == at.by || !keep ( one.who ) )
					continue;

				sight.at->calls->family_place ( sight.at, one.who, &where );
				one.point = where.position.single ( );

				if ( at.flat )
					one.point.z = 0.0f;
				else
					one.point.y += rule.lift;

				vector3 toward = one.point - at.from;
				float front = attack_front ( at, toward );

				one.distance = toward.length ( );

				if ( rule.shape == ATTACK_ARC && front < edge )
					continue;

				vector3 way = one.distance > LATHE_ATTACK_CLOSE ? toward * ( 1.0f / one.distance ) : at.forward;
				hit wall;

				one.normal = way * -1.0f;

				if ( rule.hides != 0 && one.distance > LATHE_ATTACK_CLOSE && attack_cast ( sight, at, way, one.distance, wall, rule.hides ) && !( wall.what == one.who ) )
					continue;

				take ( one, front );

			}

		}

		for ( int32_t i = 0; i < count; i++ )
			out [ i ] = found [ i ];

		return count;

	}

	template < typename keeper = attack_everyone, typename scorer = attack_unscored >
	int32_t attack_targets ( const rays& sight, const attack_rule& rule, vector3 from, quaternion turn, entity by, attack_target* out, int32_t most, const keeper& keep = keeper ( ), const scorer& score = scorer ( ) ) {

		attack_place at;

		at.from = from;
		at.turn = turn;
		at.forward = turn.forward ( );
		at.by = by;

		return attack_pick ( sight, rule, at, out, most, keep, score );

	}

	template < typename keeper = attack_everyone, typename scorer = attack_unscored >
	int32_t attack_targets_2d ( const rays& sight, const attack_rule& rule, vector2 from, float angle, entity by, attack_target* out, int32_t most, const keeper& keep = keeper ( ), const scorer& score = scorer ( ) ) {

		attack_place at;

		at.flat = true;
		at.from = { from.x, from.y, 0.0f };
		at.angle = angle;
		at.forward = { cos ( angle ), sin ( angle ), 0.0f };
		at.by = by;

		return attack_pick ( sight, rule, at, out, most, keep, score );

	}

}