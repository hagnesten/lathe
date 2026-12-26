#include "content/guests/leveling/leveling.h"
#include "content/guests/gleaming/gleaming.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/strings/writer/writer.h"

bool content::leveling_flat ( const guest_cast& cast ) {

	int32_t flat = 0;
	int32_t deep = 0;

	for ( const guest_part& one : cast.parts ) {

		if ( one.gone )
			continue;

		if ( one.type == 20 && casting_whole ( one, "orthographic", nullptr, 0 ) == 0 && casting_whole ( one, "m_Enabled", nullptr, 1 ) != 0 )
			return false;

		bool drawn = one.from && ( one.type == 212 || sheets_key ( *one.from, one.node ) == "Tilemap" );

		flat += drawn || leveling_known ( one ) ? 1 : 0;
		deep += one.type == 23 || one.type == 54 || one.type == 137 || one.type == 218 || one.type == 64 || one.type == 65 || one.type == 135 || one.type == 136 || ( one.model >= 0 && one.type == CASTING_OBJECT ) ? 1 : 0;

	}

	return flat > deep;

}

bool content::leveling_place ( guest_turn& turn, const guest_part& place, uint64_t key ) {

	stock::transform at = turning_place ( turn, place );
	stock::vector3 across = stock::rotate ( at.rotation, stock::vector3 { at.scale.x, 0.0f, 0.0f } );
	stock::vector3 up = stock::rotate ( at.rotation, stock::vector3 { 0.0f, at.scale.y, 0.0f } );
	double wide = stock::sqrt ( static_cast < double > ( across.x ) * across.x + static_cast < double > ( across.y ) * across.y );
	double high = stock::sqrt ( static_cast < double > ( up.x ) * up.x + static_cast < double > ( up.y ) * up.y );
	bool turned = static_cast < double > ( across.x ) * up.y - static_cast < double > ( across.y ) * up.x < 0.0;
	double angle = high > 0.000001 ? stock::atan2 ( static_cast < double > ( -up.x ), static_cast < double > ( up.y ) ) : stock::atan2 ( static_cast < double > ( across.y ), static_cast < double > ( across.x ) );
	const double position [ 3 ] = { turn.mirrored ? -at.position.x : at.position.x, at.position.y, at.position.z };
	const double scale [ 2 ] = { wide, high };

	angle = turn.mirrored ? -angle : angle;
	turning_numbers ( turn, key, "position.value", position, 3 );

	if ( stock::abs ( angle ) > 0.0000001 )
		turning_number ( turn, key, "rotation_2d.angle", angle );

	if ( stock::abs ( wide - 1.0 ) > 0.0000001 || stock::abs ( high - 1.0 ) > 0.0000001 )
		turning_numbers ( turn, key, "scale_2d.value", scale, 2 );

	return turned;

}

void content::leveling_camera ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	const char* names [ 4 ] = { "r", "g", "b", "a" };
	double back [ 4 ] = { 0.19, 0.3, 0.47, 1.0 };

	for ( int32_t i = 0; i < 3; i++ )
		back [ i ] = casting_real ( part, "m_BackGroundColor", names [ i ], back [ i ] );

	turning_number ( turn, key, "camera_2d.height", casting_real ( part, "orthographic size", nullptr, 5.0 ) * 2.0 );
	turning_numbers ( turn, key, "camera_2d.background", back, 4 );

}

bool content::leveling_known ( const guest_part& part ) {

	return part.type == LEVELING_BODY || part.type == LEVELING_PLATFORM || part.type == LEVELING_COMPOSITE || leveling_collides ( part );

}

bool content::leveling_collides ( const guest_part& part ) {

	return part.type == LEVELING_CIRCLE || part.type == LEVELING_POLYGON || part.type == LEVELING_BOX || part.type == LEVELING_EDGE || part.type == LEVELING_CAPSULE;

}

bool content::leveling_body ( guest_turn& turn, const guest_stand& stand, uint64_t key ) {

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];
		int64_t held = casting_whole ( part, "m_Constraints", nullptr, 0 );

		if ( part.type != LEVELING_BODY || casting_whole ( part, "m_Simulated", nullptr, 1 ) == 0 )
			continue;

		turning_number ( turn, key, "rigid_body_2d.kind", static_cast < double > ( stock::clamp < int64_t > ( casting_whole ( part, "m_BodyType", nullptr, casting_whole ( part, "m_IsKinematic", nullptr, 0 ) ), 0, 2 ) ) );
		turning_number ( turn, key, "rigid_body_2d.mass", casting_real ( part, "m_Mass", nullptr, 1.0 ) );
		turning_number ( turn, key, "rigid_body_2d.linear_damping", casting_real ( part, "m_LinearDamping", nullptr, casting_real ( part, "m_LinearDrag", nullptr, 0.0 ) ) );
		turning_number ( turn, key, "rigid_body_2d.angular_damping", casting_real ( part, "m_AngularDamping", nullptr, casting_real ( part, "m_AngularDrag", nullptr, 0.05 ) ) );
		turning_number ( turn, key, "rigid_body_2d.gravity_scale", casting_real ( part, "m_GravityScale", nullptr, 1.0 ) );
		turning_truth ( turn, key, "rigid_body_2d.lock_rotation", ( held & 4 ) != 0 );

		if ( ( held & 3 ) != 0 )
			turning_left ( turn.tally, stock::text ( "holds that keep a 2D body from moving along an axis" ) );

		return true;

	}

	return false;

}

void content::leveling_solids ( guest_turn& turn, const guest_stand& stand, uint64_t key, bool moved ) {

	const guest_part* platform = nullptr;
	bool body = false;
	bool solid = false;
	bool taken = false;

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];
		bool on = casting_whole ( part, "m_Enabled", nullptr, 1 ) != 0;

		body = body || ( part.type == LEVELING_BODY && casting_whole ( part, "m_Simulated", nullptr, 1 ) != 0 );
		platform = part.type == LEVELING_PLATFORM && on && casting_whole ( part, "m_UseOneWay", nullptr, 1 ) != 0 ? &part : platform;
		solid = solid || ( leveling_collides ( part ) && on && casting_whole ( part, "m_IsTrigger", nullptr, 0 ) == 0 );

	}

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];
		uint64_t to = taken ? turning_key ( turn, part.id, 4 ) : key;

		if ( !leveling_collides ( part ) || casting_whole ( part, "m_Enabled", nullptr, 1 ) == 0 )
			continue;

		if ( ( body ? solid : moved ) && casting_whole ( part, "m_IsTrigger", nullptr, 0 ) != 0 ) {

			turning_left ( turn.tally, stock::text ( "triggers that move with a solid body" ) );
			continue;

		}

		if ( platform && casting_whole ( part, "m_UsedByEffector", nullptr, 0 ) != 0 && !taken )
			turning_number ( turn, key, "one_way_2d.spread", stock::clamp ( casting_real ( *platform, "m_SurfaceArc", nullptr, 180.0 ) * 0.5, 0.0, 89.0 ) );

		if ( part.type == LEVELING_POLYGON || part.type == LEVELING_EDGE ) {

			leveling_outlines ( turn, part, key, taken, body, moved );
			continue;

		}

		if ( taken ) {

			turning_entity ( turn, to, stock::text ( "Collider" ), key, 0 );
			gleaming_rest ( turn, to );

		}

		leveling_solid ( turn, part, to, taken ? body || moved : moved && !body );
		taken = true;

	}

}

void content::leveling_solid ( guest_turn& turn, const guest_part& part, uint64_t key, bool part_of ) {

	const double center [ 2 ] = { casting_real ( part, "m_Offset", "x", 0.0 ) * ( turn.mirrored ? -1.0 : 1.0 ), casting_real ( part, "m_Offset", "y", 0.0 ) };
	double size [ 2 ] = { casting_real ( part, "m_Size", "x", 1.0 ), casting_real ( part, "m_Size", "y", 1.0 ) };
	bool lies = part.type == LEVELING_CAPSULE && casting_whole ( part, "m_Direction", nullptr, 0 ) == 1;
	double round = stock::max ( casting_real ( part, "m_EdgeRadius", nullptr, 0.0 ), 0.0 ) * 2.0;

	if ( part.type == LEVELING_CAPSULE && size [ 0 ] > size [ 1 ] != lies )
		size [ lies ? 0 : 1 ] = size [ lies ? 1 : 0 ];

	turning_number ( turn, key, "collider_2d.shape", part.type == LEVELING_CIRCLE ? 1.0 : part.type == LEVELING_CAPSULE && !lies ? 2.0 : 0.0 );
	turning_numbers ( turn, key, "collider_2d.center", center, 2 );

	if ( part.type == LEVELING_CIRCLE )
		turning_number ( turn, key, "collider_2d.radius", casting_real ( part, "m_Radius", nullptr, 0.5 ) );

	if ( part.type == LEVELING_CAPSULE && !lies ) {

		turning_number ( turn, key, "collider_2d.radius", size [ 0 ] * 0.5 );
		turning_number ( turn, key, "collider_2d.height", size [ 1 ] );

	}

	if ( part.type == LEVELING_BOX || lies ) {

		size [ 0 ] += round;
		size [ 1 ] += round;
		turning_numbers ( turn, key, "collider_2d.size", size, 2 );

	}

	if ( lies )
		turning_left ( turn.tally, stock::text ( "lying 2D capsules, which became boxes" ) );

	leveling_ends ( turn, part, key, part_of );

}

void content::leveling_outlines ( guest_turn& turn, const guest_part& part, uint64_t key, bool& taken, bool body, bool moved ) {

	stock::list < stock::list < stock::vector2 > > known;
	bool edge = part.type == LEVELING_EDGE;
	int32_t points = part.from ? sheets_child ( *part.from, part.node, "m_Points" ) : SHEETS_NONE;
	int32_t paths = edge ? points : part.from ? sheets_child ( *part.from, points, "m_Paths" ) : SHEETS_NONE;
	int32_t count = 0;

	for ( int32_t at = edge || paths < 0 ? paths : part.from->nodes [ paths ].first; at >= 0; at = edge ? SHEETS_NONE : part.from->nodes [ at ].next, count++ ) {

		stock::list < stock::vector2 > drawn;
		uint64_t to = taken ? turning_key ( turn, part.id, 32 + count ) : key;

		leveling_points ( turn, part, at, drawn );

		bool closed = !edge;

		if ( edge && drawn.count ( ) > 3 && drawn [ 0 ].x == drawn.back ( ).x && drawn [ 0 ].y == drawn.back ( ).y ) {

			closed = false;

			if ( leveling_area ( drawn ) < 0.0 )
				leveling_turn ( drawn );

		} else if ( edge && drawn.count ( ) > 1 && drawn.back ( ).x < drawn [ 0 ].x )
			leveling_turn ( drawn );

		if ( leveling_fewer ( drawn, closed ) )
			turning_left ( turn.tally, stock::text ( "2D outlines with more than 32 points, which became simpler" ) );

		if ( drawn.count ( ) < ( closed ? 3 : 2 ) )
			continue;

		bool hole = false;

		for ( const stock::list < stock::vector2 >& one : known )
			hole = hole || leveling_inside ( one, drawn [ 0 ] );

		if ( hole ) {

			turning_left ( turn.tally, stock::text ( "holes in 2D outlines, which are filled" ) );
			continue;

		}

		if ( taken ) {

			turning_entity ( turn, to, stock::text ( "Collider" ), key, 0 );
			gleaming_rest ( turn, to );

		}

		turning_field ( turn, to, "outline_2d.points" );

		for ( int32_t i = 0; i < LEVELING_POINTS; i++ ) {

			turning_value ( turn.out.out.letter ( ' ' ), i < drawn.count ( ) ? drawn [ i ].x : 0.0 );
			turning_value ( turn.out.out.letter ( ' ' ), i < drawn.count ( ) ? drawn [ i ].y : 0.0 );

		}

		turn.out.out.letter ( '\n' );
		turning_number ( turn, to, "outline_2d.count", drawn.count ( ) );
		turning_truth ( turn, to, "outline_2d.closed", closed );
		turning_number ( turn, to, "collider_2d.shape", 3.0 );
		leveling_ends ( turn, part, to, taken ? body || moved : moved && !body );
		taken = true;
		known.push ( drawn );

	}

}

void content::leveling_points ( const guest_turn& turn, const guest_part& part, int32_t list, stock::list < stock::vector2 >& out ) {

	const double shift [ 2 ] = { casting_real ( part, "m_Offset", "x", 0.0 ), casting_real ( part, "m_Offset", "y", 0.0 ) };

	for ( int32_t at = part.from->nodes [ list ].first; at >= 0 && out.count ( ) < LEVELING_POINTS_MOST; at = part.from->nodes [ at ].next ) {

		double x = sheets_real ( *part.from, sheets_child ( *part.from, at, "x" ), 0.0 ) + shift [ 0 ];
		double y = sheets_real ( *part.from, sheets_child ( *part.from, at, "y" ), 0.0 ) + shift [ 1 ];

		out.push ( stock::vector2 { static_cast < float > ( turn.mirrored ? -x : x ), static_cast < float > ( y ) } );

	}

	if ( part.type == LEVELING_POLYGON && leveling_area ( out ) < 0.0 )
		leveling_turn ( out );

}

bool content::leveling_fewer ( stock::list < stock::vector2 >& points, bool closed ) {

	bool cut = points.count ( ) > LEVELING_POINTS;

	while ( points.count ( ) > LEVELING_POINTS ) {

		int32_t count = points.count ( );
		int32_t least = -1;
		double lowest = 0.0;

		for ( int32_t i = closed ? 0 : 1; i < ( closed ? count : count - 1 ); i++ ) {

			const stock::vector2& a = points [ ( i + count - 1 ) % count ];
			const stock::vector2& b = points [ i ];
			const stock::vector2& c = points [ ( i + 1 ) % count ];
			double area = stock::abs ( ( static_cast < double > ( b.x ) - a.x ) * ( static_cast < double > ( c.y ) - a.y ) - ( static_cast < double > ( b.y ) - a.y ) * ( static_cast < double > ( c.x ) - a.x ) );

			if ( least < 0 || area < lowest ) {

				least = i;
				lowest = area;

			}

		}

		if ( least < 0 )
			return cut;

		points.remove ( least );

	}

	return cut;

}

void content::leveling_turn ( stock::list < stock::vector2 >& points ) {

	for ( int32_t i = 0; i < points.count ( ) / 2; i++ )
		stock::swap ( points [ i ], points [ points.count ( ) - 1 - i ] );

}

double content::leveling_area ( const stock::list < stock::vector2 >& points ) {

	double area = 0.0;

	for ( int32_t i = 0; i < points.count ( ); i++ ) {

		const stock::vector2& a = points [ i ];
		const stock::vector2& b = points [ ( i + 1 ) % points.count ( ) ];

		area += static_cast < double > ( a.x ) * b.y - static_cast < double > ( b.x ) * a.y;

	}

	return area;

}

bool content::leveling_inside ( const stock::list < stock::vector2 >& points, const stock::vector2& at ) {

	bool inside = false;

	for ( int32_t i = 0; i < points.count ( ); i++ ) {

		const stock::vector2& a = points [ i ];
		const stock::vector2& b = points [ ( i + 1 ) % points.count ( ) ];

		if ( a.y > at.y != b.y > at.y && at.x < a.x + ( b.x - a.x ) * ( at.y - a.y ) / ( b.y - a.y ) )
			inside = !inside;

	}

	return inside;

}

void content::leveling_ends ( guest_turn& turn, const guest_part& part, uint64_t key, bool part_of ) {

	guest_link surface = casting_points ( turn.cast, part, "m_Material" );
	const int32_t* file = turn.company.census.known.find ( surface.id );
	double friction = 0.4;
	double bounce = 0.0;
	sheet* held = nullptr;
	stock::text why;

	if ( file && turn.company.census.files [ *file ].kind == guest_kind::SURFACE && casting_sheet ( turn.company, turn.company.census.files [ *file ], held, why ) && !held->pages.empty ( ) ) {

		int32_t body = held->nodes [ held->pages [ 0 ].root ].first;

		friction = sheets_real ( *held, sheets_child ( *held, body, "m_Friction" ), sheets_real ( *held, sheets_child ( *held, body, "friction" ), friction ) );
		bounce = sheets_real ( *held, sheets_child ( *held, body, "m_Bounciness" ), sheets_real ( *held, sheets_child ( *held, body, "bounciness" ), bounce ) );

	}

	turning_number ( turn, key, "collider_2d.friction", friction );
	turning_number ( turn, key, "collider_2d.bounce", bounce );

	if ( casting_whole ( part, "m_IsTrigger", nullptr, 0 ) != 0 )
		turning_truth ( turn, key, "collider_2d.sensor", true );

	if ( part_of )
		turning_truth ( turn, key, "collider_2d.part", true );

}