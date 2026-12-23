#include "tests/vector_tests/vector_tests.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

tests::borrowed_calls::borrowed_calls ( ) {

	made.sine = stock::sin;
	made.cosine = stock::cos;
	made.arc_tangent = stock::atan2;
	lathe::engine_calls = &made;

}

tests::borrowed_calls::~borrowed_calls ( ) {

	lathe::engine_calls = before;

}

bool tests::vectors_meet ( lathe::vector3 a, lathe::vector3 b ) {

	return a.near ( b, 0.0001f );

}

void tests::vectors_measure_and_turn ( check& report ) {

	borrowed_calls calls;
	lathe::vector3 a = { 1.0f, 2.0f, 2.0f };
	lathe::vector3d far = { 1000000.25, 0.0, 0.0 };

	report.close ( a.length ( ), 3.0, 0.00001, "length" );
	report.close ( lathe::vector3 { 3.0f, 50.0f, 4.0f }.length_2d ( ), 5.0, 0.00001, "length_2d leaves the height out" );
	report.close ( a.dot ( { 3.0f, -1.0f, 2.0f } ), 5.0, 0.00001, "dot" );
	report.expect ( a.cross ( { 3.0f, -1.0f, 2.0f } ) == lathe::vector3 { 6.0f, 4.0f, -7.0f }, "cross" );
	report.close ( a.distance ( { 1.0f, 5.0f, 6.0f } ), 5.0, 0.00001, "distance" );
	report.expect ( vectors_meet ( a.normalized ( ) * 3.0f, a ), "normalized keeps the direction" );
	report.expect ( lathe::vector3 ( ).normalized ( ) == lathe::vector3 ( ), "a vector without length stays zero" );
	report.close ( a.limited ( 1.5f ).length ( ), 1.5, 0.00001, "limited shortens" );
	report.expect ( a.limited ( 9.0f ) == a, "limited leaves a short one" );
	report.expect ( a.lerp ( { 3.0f, 4.0f, 4.0f }, 0.5f ) == lathe::vector3 { 2.0f, 3.0f, 3.0f }, "lerp" );
	report.expect ( lathe::vector3 ( ).toward ( { 0.0f, 0.0f, 4.0f }, 1.0f ) == lathe::vector3 { 0.0f, 0.0f, 1.0f }, "toward takes one step" );
	report.expect ( lathe::vector3 ( ).toward ( { 0.0f, 0.0f, 0.5f }, 1.0f ) == lathe::vector3 { 0.0f, 0.0f, 0.5f }, "and does not go past" );
	report.expect ( lathe::vector3 { 2.0f, 3.0f, 0.0f }.project ( { 5.0f, 0.0f, 0.0f } ) == lathe::vector3 { 2.0f, 0.0f, 0.0f }, "project" );
	report.close ( lathe::vector3 { 1.0f, 0.0f, 0.0f }.angle ( { 0.0f, 2.0f, 0.0f } ), LATHE_PI * 0.5, 0.00001, "the angle between two" );
	report.close ( lathe::vector2 { 0.0f, 2.0f }.angle ( ), LATHE_PI * 0.5, 0.00001, "the angle of one in 2D" );
	report.expect ( lathe::vector2 { 1.0f, 0.0f }.rotated ( LATHE_PI * 0.5f ).near ( { 0.0f, 1.0f }, 0.0001f ), "rotated turns to the left" );
	report.expect ( lathe::vector2 { 1.0f, 0.0f }.perpendicular ( ) == lathe::vector2 { 0.0f, 1.0f }, "perpendicular too" );
	far += lathe::vector3 { 0.5f, 0.0f, 0.0f };
	report.expect ( far == lathe::vector3d { 1000000.75, 0.0, 0.0 }, "a place far out moves by a small step exactly" );

}

void tests::quaternions_turn_blend_and_face ( check& report ) {

	borrowed_calls calls;
	lathe::vector3 up = { 0.0f, 1.0f, 0.0f };
	lathe::quaternion quarter = lathe::quaternion_around ( up, LATHE_PI * 0.5f );
	lathe::quaternion half = lathe::quaternion_around ( up, LATHE_PI );
	const lathe::vector3 ways [ 7 ] = { { 0.0f, 0.0f, -1.0f }, { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 0.0f }, { -3.0f, 0.0f, 0.0f }, { 1.0f, 2.0f, -3.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, -1.0f, 0.0f } };

	report.expect ( vectors_meet ( quarter * lathe::vector3 { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f } ), "a quarter turn" );
	report.expect ( vectors_meet ( ( quarter * quarter ).forward ( ), half.forward ( ) ), "two quarters are a half" );
	report.expect ( vectors_meet ( quarter.inverse ( ) * ( quarter * ways [ 4 ] ), ways [ 4 ] ), "the inverse turns back" );
	report.close ( quarter.angle ( half ), LATHE_PI * 0.5, 0.0001, "the angle between two turns" );
	report.close ( lathe::quaternion ( ).slerp ( quarter, 0.5f ).angle ( quarter ), LATHE_PI * 0.25, 0.0001, "slerp goes half way" );
	report.close ( lathe::quaternion ( ).toward ( quarter, 0.1f ).angle ( { } ), 0.1, 0.0001, "toward takes one step" );
	report.expect ( lathe::quaternion ( ).toward ( quarter, 9.0f ) == quarter, "and stops at the turn" );
	report.expect ( vectors_meet ( lathe::quaternion_between ( ways [ 4 ], ways [ 3 ] ) * ways [ 4 ].normalized ( ), ways [ 3 ].normalized ( ) ), "between two directions" );
	report.expect ( vectors_meet ( lathe::quaternion_between ( up, -up ) * up, -up ), "opposite ones too" );

	for ( const lathe::vector3& way : ways ) {

		lathe::quaternion facing = lathe::quaternion_facing ( way );

		report.expect ( vectors_meet ( facing.forward ( ), way.normalized ( ) ), "facing looks along the direction" );
		report.close ( facing.length ( ), 1.0, 0.0001, "and has length one" );

		if ( way.x != 0.0f || way.z != 0.0f )
			report.expect ( facing.right ( ).y < 0.0001f && facing.right ( ).y > -0.0001f && facing.up ( ).y > 0.0f, "and stands upright" );

	}

}

void tests::vector_tests ( suite& into ) {

	into.add ( "vectors_measure_and_turn", vectors_measure_and_turn );
	into.add ( "quaternions_turn_blend_and_face", quaternions_turn_blend_and_face );

}