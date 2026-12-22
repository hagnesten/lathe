#include "tests/math_space_tests/math_space_tests.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

stock::vector3 tests::space_random_vector ( stock::random_state& random, float size ) {

	return { stock::random_between ( random, -size, size ), stock::random_between ( random, -size, size ), stock::random_between ( random, -size, size ) };

}

stock::quaternion tests::space_random_rotation ( stock::random_state& random ) {

	stock::vector3 axis = space_random_vector ( random, 1.0f );

	if ( stock::length ( axis ) < 0.01f )
		axis = { 0.0f, 1.0f, 0.0f };

	return stock::axis_angle ( axis, stock::random_between ( random, -stock::pi_float, stock::pi_float ) );

}

void tests::space_vectors_measure_and_combine ( check& report ) {

	const stock::vector3 x = { 1.0f, 0.0f, 0.0f };
	const stock::vector3 y = { 0.0f, 1.0f, 0.0f };
	const stock::vector3 z = { 0.0f, 0.0f, 1.0f };

	report.expect ( stock::length ( stock::vector2 { 3.0f, 4.0f } ) == 5.0f && stock::length ( stock::vector3 { 2.0f, 3.0f, 6.0f } ) == 7.0f, "lengths of whole triples are exact" );
	report.expect ( stock::cross ( x, y ) == z && stock::cross ( y, z ) == x && stock::cross ( z, x ) == y, "cross products follow the right hand" );
	report.expect ( stock::dot ( stock::vector3 { 1.0f, 2.0f, 3.0f }, stock::vector3 { 4.0f, 5.0f, 6.0f } ) == 32.0f, "dot products add the products" );
	report.expect ( stock::normalize ( stock::vector3 ( ) ) == stock::vector3 ( ) && stock::normalize ( stock::vector3 { 0.0f, 0.0f, 5.0f } ) == z, "normalizing keeps zero at zero" );
	report.expect ( stock::reflect ( stock::vector3 { 1.0f, -1.0f, 0.0f }, y ) == stock::vector3 { 1.0f, 1.0f, 0.0f }, "a reflection turns the part along the normal" );
	report.expect ( stock::project ( stock::vector3 { 3.0f, 4.0f, 0.0f }, x * 2.0f ) == stock::vector3 { 3.0f, 0.0f, 0.0f }, "a projection keeps the part along the line" );
	report.expect ( stock::near ( stock::turn ( stock::vector2 { 1.0f, 0.0f }, stock::half_pi_float ), stock::vector2 { 0.0f, 1.0f }, 1e-6f ), "a positive 2D turn takes +X to +Y" );
	report.expect ( stock::abs ( stock::angle_between ( x, y ) - stock::half_pi_float ) < 1e-6f && stock::angle_between ( x, x ) == 0.0f, "angles between vectors" );
	report.expect ( stock::lerp ( x, y, 0.25f ) == stock::vector3 { 0.75f, 0.25f, 0.0f } && stock::min ( x, y ) == stock::vector3 ( ) && stock::max ( x, y ) == stock::vector3 { 1.0f, 1.0f, 0.0f }, "blends and bounds work on each part" );

	stock::random_state random = stock::random_seeded ( 31 );
	bool square = true;

	for ( int32_t i = 0; i < 1000; i++ ) {

		stock::vector3 v = space_random_vector ( random, 10.0f );
		stock::vector3 side = stock::any_perpendicular ( v );

		square = square && stock::abs ( stock::dot ( stock::normalize ( v ), side ) ) < 1e-5f && stock::abs ( stock::length ( side ) - 1.0f ) < 1e-5f;

	}

	report.expect ( square, "any_perpendicular gives a unit vector at a right angle" );

}

void tests::space_matrices_follow_the_conventions ( check& report ) {

	const float quarter = stock::half_pi_float;

	report.expect ( stock::near ( stock::transform_vector ( stock::rotation_z ( quarter ), { 1.0f, 0.0f, 0.0f } ), { 0.0f, 1.0f, 0.0f }, 1e-6f ), "turning about +Z takes +X to +Y" );
	report.expect ( stock::near ( stock::transform_vector ( stock::rotation_x ( quarter ), { 0.0f, 1.0f, 0.0f } ), { 0.0f, 0.0f, 1.0f }, 1e-6f ), "turning about +X takes +Y to +Z" );
	report.expect ( stock::near ( stock::transform_vector ( stock::rotation_y ( quarter ), { 0.0f, 0.0f, 1.0f } ), { 1.0f, 0.0f, 0.0f }, 1e-6f ), "turning about +Y takes +Z to +X" );
	report.expect ( stock::near ( stock::transform_vector ( stock::rotation_y ( quarter ), { 0.0f, 0.0f, -1.0f } ), { -1.0f, 0.0f, 0.0f }, 1e-6f ), "so a positive yaw turns the forward axis to the left" );
	report.expect ( stock::transform_point ( stock::translation ( { 1.0f, 2.0f, 3.0f } ), { 1.0f, 1.0f, 1.0f } ) == stock::vector3 { 2.0f, 3.0f, 4.0f } && stock::transform_vector ( stock::translation ( { 1.0f, 2.0f, 3.0f } ), { 1.0f, 1.0f, 1.0f } ) == stock::vector3 { 1.0f, 1.0f, 1.0f }, "points move and directions do not" );

	stock::matrix4 view = stock::look_at ( { 1.0f, 2.0f, 3.0f }, { 1.0f, 2.0f, -7.0f }, { 0.0f, 1.0f, 0.0f } );

	report.expect ( stock::near ( stock::transform_point ( view, { 1.0f, 2.0f, 3.0f } ), { 0.0f, 0.0f, 0.0f }, 1e-6f ), "a view puts the eye at the origin" );
	report.expect ( stock::near ( stock::transform_point ( view, { 1.0f, 2.0f, -7.0f } ), { 0.0f, 0.0f, -10.0f }, 1e-5f ), "and what it looks at down -Z" );
	report.expect ( stock::near ( stock::transform_point ( view, { 2.0f, 3.0f, 3.0f } ), { 1.0f, 1.0f, 0.0f }, 1e-6f ), "with +X right and +Y up" );

	stock::matrix4 down = stock::look_at ( { 0.0f, 5.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } );
	stock::matrix3 turned = stock::upper ( down );

	report.expect ( stock::abs ( stock::determinant ( turned ) - 1.0f ) < 1e-5f && stock::near ( stock::transform_point ( down, { 0.0f, 0.0f, 0.0f } ), { 0.0f, 0.0f, -5.0f }, 1e-5f ), "looking straight along the up axis still gives a turn" );

	stock::matrix4 lens = stock::perspective ( stock::half_pi_float, 2.0f, 0.1f, 100.0f );

	report.expect ( stock::abs ( stock::project_point ( lens, { 0.0f, 0.0f, -0.1f } ).z - 1.0f ) < 1e-6f && stock::abs ( stock::project_point ( lens, { 0.0f, 0.0f, -100.0f } ).z ) < 1e-6f, "reversed depth: the near plane at 1, the far plane at 0" );
	report.expect ( stock::near ( stock::project_point ( lens, { 1.0f, 1.0f, -1.0f } ), { 0.5f, 1.0f, stock::project_point ( lens, { 0.0f, 0.0f, -1.0f } ).z }, 1e-6f ), "clip space has +Y up and the width scaled by the aspect" );

	stock::matrix4 endless = stock::perspective_infinite ( stock::half_pi_float, 1.0f, 0.1f );

	report.expect ( stock::project_point ( endless, { 0.0f, 0.0f, -0.1f } ).z == 1.0f && stock::project_point ( endless, { 0.0f, 0.0f, -1e7f } ).z < 1e-7f, "the endless form goes from 1 at the near plane toward 0" );

	stock::matrix4 standard = stock::perspective_standard ( stock::half_pi_float, 1.0f, 0.1f, 100.0f );

	report.expect ( stock::abs ( stock::project_point ( standard, { 0.0f, 0.0f, -0.1f } ).z ) < 1e-6f && stock::abs ( stock::project_point ( standard, { 0.0f, 0.0f, -100.0f } ).z - 1.0f ) < 1e-5f, "the standard form runs from 0 to 1" );

	stock::matrix4 flat = stock::orthographic ( -2.0f, 2.0f, -1.0f, 1.0f, 0.5f, 10.0f );
	stock::matrix4 flat_standard = stock::orthographic_standard ( -2.0f, 2.0f, -1.0f, 1.0f, 0.5f, 10.0f );

	report.expect ( stock::near ( stock::project_point ( flat, { 2.0f, 1.0f, -0.5f } ), { 1.0f, 1.0f, 1.0f }, 1e-6f ) && stock::near ( stock::project_point ( flat, { -2.0f, -1.0f, -10.0f } ), { -1.0f, -1.0f, 0.0f }, 1e-6f ), "orthographic boxes map to the clip cube, reversed" );
	report.expect ( stock::abs ( stock::project_point ( flat_standard, { 0.0f, 0.0f, -0.5f } ).z ) < 1e-6f && stock::abs ( stock::project_point ( flat_standard, { 0.0f, 0.0f, -10.0f } ).z - 1.0f ) < 1e-6f, "or standard" );

}

void tests::space_matrices_invert ( check& report ) {

	stock::random_state random = stock::random_seeded ( 77 );
	bool general = true;
	bool affine = true;
	bool flips = true;
	float worst = 0.0f;

	for ( int32_t i = 0; i < 500; i++ ) {

		stock::vector3 size = { stock::random_between ( random, 0.3f, 3.0f ), stock::random_between ( random, 0.3f, 3.0f ), stock::random_between ( random, 0.3f, 3.0f ) };
		stock::matrix4 m = stock::translation ( space_random_vector ( random, 20.0f ) ) * stock::rotation ( space_random_rotation ( random ) ) * stock::scaling ( size );
		stock::matrix4 full = stock::perspective ( stock::random_between ( random, 0.5f, 2.0f ), stock::random_between ( random, 0.5f, 2.5f ), 0.1f, 50.0f ) * m;
		stock::matrix4 back;
		stock::matrix4 quick;
		stock::matrix4 full_back;

		affine = affine && stock::invert ( m, back ) && stock::invert_affine ( m, quick ) && stock::near ( m * back, stock::matrix4 ( ), 1e-5f ) && stock::near ( back, quick, 1e-4f );
		general = general && stock::invert ( full, full_back );
		flips = flips && stock::near ( stock::transpose ( stock::transpose ( full ) ), full, 0.0f );

		stock::matrix4 one = full * full_back;

		for ( int32_t r = 0; r < 4; r++ )
			for ( int32_t c = 0; c < 4; c++ )
				worst = stock::max ( worst, stock::abs ( stock::matrix_at ( one, r, c ) - ( r == c ? 1.0f : 0.0f ) ) );

	}

	stock::writer line;

	line.add ( "projective matrices invert, worst error " ).fixed ( static_cast < double > ( worst ), 7 );
	report.expect ( affine, "affine matrices invert both ways to the same inverse" );
	report.expect ( general && worst < 1e-3f, line.get ( ) );
	report.expect ( flips, "transposing twice gives the matrix back" );

	stock::matrix4 flat = stock::scaling ( { 2.0f, 0.0f, 1.0f } );
	stock::matrix4 out;
	stock::matrix3 small;

	report.expect ( !stock::invert ( flat, out ) && !stock::invert_affine ( flat, out ) && !stock::invert ( stock::upper ( flat ), small ), "a flattened matrix has no inverse" );
	report.expect ( stock::determinant ( stock::scaling ( { 2.0f, 3.0f, 4.0f } ) ) == 24.0f && stock::determinant ( stock::upper ( stock::scaling ( { 2.0f, 3.0f, 4.0f } ) ) ) == 24.0f, "the determinant is the volume" );

	stock::matrix4 stretched = stock::scaling ( { 4.0f, 1.0f, 1.0f } ) * stock::rotation_z ( 0.3f );
	stock::matrix3 normals;
	stock::vector3 surface = stock::normalize ( stock::vector3 { 1.0f, 1.0f, 0.0f } );
	stock::vector3 along = { 1.0f, -1.0f, 0.0f };

	report.expect ( stock::normal_matrix ( stretched, normals ) && stock::abs ( stock::dot ( normals * surface, stock::transform_vector ( stretched, along ) ) ) < 1e-5f, "normals stay at right angles to their surfaces under stretching" );

}

void tests::space_quaternions_rotate_like_matrices ( check& report ) {

	stock::random_state random = stock::random_seeded ( 5 );
	bool same = true;
	bool chained = true;
	bool undone = true;
	bool rebuilt = true;
	bool between = true;
	bool looked = true;
	bool axes = true;

	for ( int32_t i = 0; i < 1000; i++ ) {

		stock::quaternion a = space_random_rotation ( random );
		stock::quaternion b = space_random_rotation ( random );
		stock::vector3 v = space_random_vector ( random, 5.0f );
		stock::vector3 w = space_random_vector ( random, 5.0f );
		stock::vector3 axis;
		float angle = 0.0f;

		same = same && stock::near ( stock::rotate ( a, v ), stock::rotation_matrix ( a ) * v, 1e-5f );
		chained = chained && stock::near ( stock::rotate ( a * b, v ), stock::rotate ( a, stock::rotate ( b, v ) ), 1e-5f );
		undone = undone && stock::near ( a * stock::conjugate ( a ), stock::quaternion ( ), 1e-6f ) && stock::near ( stock::inverse ( stock::quaternion { a.x * 3.0f, a.y * 3.0f, a.z * 3.0f, a.w * 3.0f } ) * stock::quaternion { a.x * 3.0f, a.y * 3.0f, a.z * 3.0f, a.w * 3.0f }, stock::quaternion ( ), 1e-6f );
		rebuilt = rebuilt && stock::near ( stock::from_matrix ( stock::rotation_matrix ( a ) ), a, 1e-5f );
		stock::to_axis_angle ( a, axis, angle );
		rebuilt = rebuilt && stock::near ( stock::axis_angle ( axis, angle ), a, 1e-5f );
		between = between && ( stock::length ( v ) < 0.01f || stock::length ( w ) < 0.01f || stock::near ( stock::rotate ( stock::rotation_between ( v, w ), stock::normalize ( v ) ), stock::normalize ( w ), 1e-4f ) );

		stock::quaternion facing = stock::look_rotation ( v, { 0.0f, 1.0f, 0.0f } );

		looked = looked && ( stock::length ( v ) < 0.01f || stock::near ( stock::rotate ( facing, { 0.0f, 0.0f, -1.0f } ), stock::normalize ( v ), 1e-5f ) );

	}

	const stock::vector3 every [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

	for ( stock::vector3 one : every ) {

		stock::quaternion half = stock::axis_angle ( one, stock::pi_float );

		axes = axes && stock::near ( stock::from_matrix ( stock::rotation_matrix ( half ) ), half, 1e-6f );
		axes = axes && stock::near ( stock::rotate ( stock::rotation_between ( one, -one ), one ), -one, 1e-6f );

	}

	report.expect ( same, "rotating by a quaternion matches its matrix" );
	report.expect ( chained, "a product rotates by the right one first" );
	report.expect ( undone, "the conjugate undoes a unit rotation and the inverse any rotation" );
	report.expect ( rebuilt, "matrices and axis-angle pairs turn back into the same rotation" );
	report.expect ( axes, "half turns rebuild through every branch, and opposite vectors find a half turn" );
	report.expect ( between, "the rotation between two directions takes one to the other" );
	report.expect ( looked, "a look rotation turns -Z to face forward" );
	report.expect ( stock::rotate ( stock::look_rotation ( { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f } ), { 0.0f, 1.0f, 0.0f } ) == stock::vector3 { 0.0f, 1.0f, 0.0f }, "and keeps up as up" );

	stock::quaternion a = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, 0.2f );
	stock::quaternion b = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, 1.4f );
	stock::quaternion middle = stock::slerp ( a, b, 0.5f );

	report.expect ( stock::near ( stock::slerp ( a, b, 0.0f ), a, 1e-6f ) && stock::near ( stock::slerp ( a, b, 1.0f ), b, 1e-6f ), "slerp starts and ends at its ends" );
	report.expect ( stock::near ( middle, stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, 0.8f ), 1e-6f ), "and turns at an even pace" );
	report.expect ( stock::near ( stock::slerp ( a, stock::quaternion { -b.x, -b.y, -b.z, -b.w }, 0.5f ), middle, 1e-6f ), "along the short way" );
	report.expect ( stock::abs ( stock::angle_between ( a, b ) - 1.2f ) < 1e-5f, "angles between rotations" );

}

void tests::space_euler_angles_turn_yaw_pitch_roll ( check& report ) {

	stock::random_state random = stock::random_seeded ( 9 );
	bool order = true;
	bool round = true;

	for ( int32_t i = 0; i < 1000; i++ ) {

		float yaw = stock::random_between ( random, -3.1f, 3.1f );
		float pitch = stock::random_between ( random, -1.5f, 1.5f );
		float roll = stock::random_between ( random, -3.1f, 3.1f );
		stock::quaternion turned = stock::from_euler ( yaw, pitch, roll );
		stock::matrix4 built = stock::rotation_y ( yaw ) * stock::rotation_x ( pitch ) * stock::rotation_z ( roll );
		float back_yaw = 0.0f;
		float back_pitch = 0.0f;
		float back_roll = 0.0f;

		order = order && stock::near ( stock::rotation ( turned ), built, 1e-5f );
		stock::to_euler ( turned, back_yaw, back_pitch, back_roll );
		round = round && stock::abs ( back_yaw - yaw ) < 1e-3f && stock::abs ( back_pitch - pitch ) < 1e-3f && stock::abs ( back_roll - roll ) < 1e-3f;

	}

	report.expect ( order, "roll turns first, then pitch, then yaw about the world's up axis" );
	report.expect ( round, "and the angles read back" );

	float yaw = 0.0f;
	float pitch = 0.0f;
	float roll = 0.0f;
	stock::quaternion straight_up = stock::from_euler ( 0.7f, stock::half_pi_float, 0.0f );

	stock::to_euler ( straight_up, yaw, pitch, roll );
	report.expect ( stock::abs ( pitch - stock::half_pi_float ) < 1e-3f && roll == 0.0f && stock::near ( stock::from_euler ( yaw, pitch, roll ), straight_up, 1e-3f ), "looking straight up keeps the yaw and drops the roll" );

}

void tests::space_transforms_match_their_matrices ( check& report ) {

	stock::random_state random = stock::random_seeded ( 13 );
	bool points = true;
	bool combined = true;
	bool undone = true;
	bool decomposed = true;

	for ( int32_t i = 0; i < 500; i++ ) {

		stock::transform a;
		stock::transform b;
		float even = stock::random_between ( random, 0.5f, 2.0f );

		a.position = space_random_vector ( random, 10.0f );
		a.rotation = space_random_rotation ( random );
		a.scale = { even, even, even };
		b.position = space_random_vector ( random, 10.0f );
		b.rotation = space_random_rotation ( random );
		b.scale = { stock::random_between ( random, 0.5f, 2.0f ), stock::random_between ( random, 0.5f, 2.0f ), stock::random_between ( random, 0.5f, 2.0f ) };

		stock::vector3 p = space_random_vector ( random, 5.0f );
		stock::transform found;

		points = points && stock::near ( stock::transform_point ( b, p ), stock::transform_point ( stock::transform_matrix ( b ), p ), 1e-4f );
		combined = combined && stock::near ( stock::transform_matrix ( stock::transform_combine ( a, b ) ), stock::transform_matrix ( a ) * stock::transform_matrix ( b ), 1e-4f );
		undone = undone && stock::near ( stock::transform_point ( stock::transform_inverse ( a ), stock::transform_point ( a, p ) ), p, 1e-4f );
		decomposed = decomposed && stock::transform_from_matrix ( stock::transform_matrix ( b ), found ) && stock::near ( found, b, 1e-4f );

	}

	report.expect ( points, "a transform moves points like its matrix" );
	report.expect ( combined, "a parent and child combine like their matrices" );
	report.expect ( undone, "the inverse undoes a transform" );
	report.expect ( decomposed, "a matrix splits back into position, rotation and scale" );

	stock::transform mirrored;
	stock::transform found;

	mirrored.scale = { -1.0f, 2.0f, 1.0f };
	report.expect ( stock::transform_from_matrix ( stock::transform_matrix ( mirrored ), found ) && found.scale.x < 0.0f && stock::near ( stock::transform_matrix ( found ), stock::transform_matrix ( mirrored ), 1e-6f ), "a mirror keeps its flip in the scale" );
	report.expect ( !stock::transform_from_matrix ( stock::scaling ( { 1.0f, 0.0f, 1.0f } ), found ), "a flattened matrix does not split" );

	stock::transform start;
	stock::transform end;

	end.position = { 2.0f, 0.0f, 0.0f };
	end.rotation = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, 1.0f );
	end.scale = { 3.0f, 3.0f, 3.0f };
	report.expect ( stock::near ( stock::transform_lerp ( start, end, 0.5f ).position, { 1.0f, 0.0f, 0.0f }, 1e-6f ) && stock::near ( stock::transform_lerp ( start, end, 0.5f ).rotation, stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, 0.5f ), 1e-6f ) && stock::transform_lerp ( start, end, 0.5f ).scale.x == 2.0f, "transforms blend each part its own way" );

}

void tests::space_math_keeps_its_bits ( check& report ) {

	stock::random_state random = stock::random_seeded ( 2027 );
	uint64_t hash = 0xCBF29CE484222325ull;

	auto mix = [ & ] ( float value ) {

		uint32_t bits = stock::float_bits ( value );

		for ( int32_t i = 0; i < 4; i++ ) {

			hash ^= ( bits >> ( i * 8 ) ) & 0xFFu;
			hash *= 0x100000001B3ull;

		}

	};

	for ( int32_t i = 0; i < 2000; i++ ) {

		stock::quaternion a = space_random_rotation ( random );
		stock::quaternion b = space_random_rotation ( random );
		stock::vector3 v = space_random_vector ( random, 10.0f );
		stock::matrix4 m = stock::translation ( v ) * stock::rotation ( a ) * stock::scaling ( { 1.0f, 2.0f, 0.5f } );
		stock::matrix4 back;
		stock::quaternion c = stock::slerp ( a, b, 0.3f );
		float yaw = 0.0f;
		float pitch = 0.0f;
		float roll = 0.0f;

		stock::invert ( stock::perspective ( 1.0f, 1.5f, 0.1f, 80.0f ) * m, back );
		stock::to_euler ( c, yaw, pitch, roll );

		for ( const stock::vector4& column : back.columns ) {

			mix ( column.x );
			mix ( column.y );
			mix ( column.z );
			mix ( column.w );

		}

		stock::vector3 turned = stock::rotate ( stock::look_rotation ( v, { 0.0f, 1.0f, 0.0f } ), stock::cross ( v, { 1.0f, 2.0f, 3.0f } ) );

		mix ( turned.x );
		mix ( turned.y );
		mix ( turned.z );
		mix ( yaw );
		mix ( pitch );
		mix ( roll );

	}

	stock::writer line;

	line.add ( "the same inputs give the same bits in every build: " ).hex ( hash, 16 );
	report.expect ( hash == MATH_SPACE_HASH, line.get ( ) );

}

void tests::space_positions_stay_precise_far_away ( check& report ) {

	stock::vector3d far = { 1.0e8, -2.5e7, 3.0e6 };
	stock::vector3d step = stock::offset ( far, { 0.001f, 0.0f, -0.002f } );
	stock::vector3 seen = stock::relative ( step, far );

	report.expect ( stock::abs ( seen.x - 0.001f ) < 1e-6f && stock::abs ( seen.z + 0.002f ) < 1e-6f, "a millimeter step a hundred thousand kilometers out survives" );

	stock::vector3 lost = stock::rough ( step ) - stock::rough ( far );

	report.expect ( lost.x == 0.0f, "where plain floats lose it" );
	report.expect ( stock::precise ( stock::vector3 { 1.5f, 2.0f, -3.25f } ) == stock::vector3d { 1.5, 2.0, -3.25 } && stock::rough ( stock::vector3d { 1.5, 2.0, -3.25 } ) == stock::vector3 { 1.5f, 2.0f, -3.25f }, "widening and narrowing are exact for floats" );
	report.expect ( stock::distance ( stock::vector3d { 0.0, 3.0, 0.0 }, stock::vector3d { 4.0, 0.0, 0.0 } ) == 5.0 && stock::near ( stock::normalize ( stock::vector3d { 0.0, 0.0, 2.0 } ), { 0.0, 0.0, 1.0 }, 0.0 ), "lengths and directions" );
	report.expect ( stock::cross ( stock::vector3d { 1.0, 0.0, 0.0 }, stock::vector3d { 0.0, 1.0, 0.0 } ) == stock::vector3d { 0.0, 0.0, 1.0 } && stock::lerp ( far, step, 0.0 ) == far, "cross products and blends" );
	report.expect ( stock::relative ( stock::vector2d { 5.0e9, 1.0 }, stock::vector2d { 5.0e9, 0.5 } ) == stock::vector2 { 0.0f, 0.5f }, "and in 2D" );

}

void tests::wide_math_matches_one_at_a_time ( check& report ) {

	stock::random_state random = stock::random_seeded ( 53 );
	bool same = true;

	for ( int32_t round = 0; round < 2000 && same; round++ ) {

		stock::vector3 a [ WIDE_LANES ];
		stock::vector3 b [ WIDE_LANES ];
		stock::wide_vector3 wide_a;
		stock::wide_vector3 wide_b;

		for ( int32_t lane = 0; lane < WIDE_LANES; lane++ ) {

			a [ lane ] = space_random_vector ( random, 100.0f );
			b [ lane ] = space_random_vector ( random, 100.0f );
			stock::wide_set ( wide_a, lane, a [ lane ] );
			stock::wide_set ( wide_b, lane, b [ lane ] );

		}

		stock::wide_vector3 crossed = stock::cross ( wide_a, wide_b );
		stock::wide_float dotted = stock::dot ( wide_a, wide_b );
		stock::wide_float root = stock::wide_sqrt ( stock::dot ( wide_a, wide_a ) );
		stock::wide_float larger = stock::wide_max ( wide_a.x, wide_b.x );

		for ( int32_t lane = 0; lane < WIDE_LANES; lane++ ) {

			stock::vector3 made = { crossed.x [ lane ], crossed.y [ lane ], crossed.z [ lane ] };

			same = same && made == stock::cross ( a [ lane ], b [ lane ] ) && dotted [ lane ] == stock::dot ( a [ lane ], b [ lane ] );
			same = same && root [ lane ] == stock::length ( a [ lane ] ) && larger [ lane ] == stock::max ( a [ lane ].x, b [ lane ].x );

		}

	}

	report.expect ( same, "products, roots and the larger of two come out bit for bit the same four at a time" );

	float numbers [ 17 ];

	for ( int32_t i = 0; i < 17; i++ )
		numbers [ i ] = static_cast < float > ( i );

	stock::wide_float rows [ 4 ] = { stock::wide_load ( numbers + 1 ), stock::wide_load ( numbers + 5 ), stock::wide_load ( numbers + 9 ), stock::wide_load ( numbers + 13 ) };
	bool turned = true;

	stock::wide_turn ( rows [ 0 ], rows [ 1 ], rows [ 2 ], rows [ 3 ] );

	for ( int32_t r = 0; r < 4; r++ )
		for ( int32_t c = 0; c < 4; c++ )
			turned = turned && rows [ r ] [ c ] == static_cast < float > ( 1 + c * 4 + r );

	report.expect ( turned, "turning four rows makes them columns, read from any address" );

}

void tests::fixed_point_rounds_like_exact_arithmetic ( check& report ) {

	report.expect ( stock::fixed_of ( 3 ).raw == 3ll << 32 && stock::fixed_of ( -2 ).raw == -2ll * FIXED_ONE && stock::fixed_real ( stock::fixed_of ( 1.25 ) ) == 1.25, "whole numbers and halves are exact" );
	report.expect ( stock::fixed_of ( 1.5 ) * stock::fixed_of ( -2.25 ) == stock::fixed_of ( -3.375 ) && stock::fixed_of ( 7 ) / stock::fixed_of ( 2 ) == stock::fixed_of ( 3.5 ), "products and quotients of exact values are exact" );
	report.expect ( stock::fixed_real ( stock::fixed_of ( 1 ) / stock::fixed_of ( 3 ) ) == 1431655765.0 / 4294967296.0 && stock::fixed_real ( stock::fixed_of ( 2 ) / stock::fixed_of ( 3 ) ) == 2863311531.0 / 4294967296.0, "quotients round to the nearest step" );
	report.expect ( stock::fixed_of ( -1 ) / stock::fixed_of ( 3 ) == -( stock::fixed_of ( 1 ) / stock::fixed_of ( 3 ) ), "and are symmetric around zero" );
	report.expect ( stock::fixed_sqrt ( stock::fixed_of ( 4 ) ) == stock::fixed_of ( 2 ) && stock::fixed_sqrt ( stock::fixed_of ( 2.25 ) ) == stock::fixed_of ( 1.5 ) && stock::fixed_sqrt ( stock::fixed_of ( -1 ) ).raw == 0, "square roots" );
	report.expect ( stock::fixed_floor ( stock::fixed_of ( -1.25 ) ) == stock::fixed_of ( -2 ) && stock::fixed_ceil ( stock::fixed_of ( -1.25 ) ) == stock::fixed_of ( -1 ) && stock::fixed_round ( stock::fixed_of ( 2.5 ) ) == stock::fixed_of ( 3 ) && stock::fixed_whole ( stock::fixed_of ( -0.5 ) ) == -1, "floor, ceiling, rounding and the whole part" );
	report.expect ( stock::fixed_of ( 2000000000 ) * stock::fixed_of ( 2000000000 ) == stock::fixed_raw ( FIXED_MOST ) && stock::fixed_of ( -1 ) / stock::fixed_of ( 0 ) == stock::fixed_raw ( FIXED_LEAST ) && stock::fixed_of ( 1.0e30 ) == stock::fixed_raw ( FIXED_MOST ), "overflow saturates instead of wrapping" );

	stock::random_state random = stock::random_seeded ( 41 );
	bool close = true;
	double step = 1.0 / 4294967296.0;

	for ( int32_t i = 0; i < 20000 && close; i++ ) {

		stock::fixed a = stock::fixed_raw ( static_cast < int64_t > ( ( static_cast < uint64_t > ( stock::random_next ( random ) ) << 32 ) | stock::random_next ( random ) ) >> 22 );
		stock::fixed b = stock::fixed_raw ( static_cast < int64_t > ( ( static_cast < uint64_t > ( stock::random_next ( random ) ) << 32 ) | stock::random_next ( random ) ) >> 22 );
		double x = stock::fixed_real ( a );
		double y = stock::fixed_real ( b );
		double product = stock::fixed_real ( a * b );
		double sum = stock::fixed_real ( a + b );

		close = stock::abs ( sum - ( x + y ) ) <= step && stock::abs ( product - x * y ) <= step * 0.5 + stock::abs ( x * y ) * 1e-15;

		if ( close && b.raw != 0 && stock::abs ( x / y ) < 1.0e9 )
			close = stock::abs ( stock::fixed_real ( a / b ) - x / y ) <= step * 0.5 + stock::abs ( x / y ) * 1e-15;

		if ( close && a.raw > 0 )
			close = stock::abs ( stock::fixed_real ( stock::fixed_sqrt ( a ) ) - stock::sqrt ( x ) ) <= step * 0.5 + stock::sqrt ( x ) * 1e-15;

	}

	report.expect ( close, "random sums, products, quotients and roots land within half a step of the exact result" );

}

void tests::math_space_tests ( suite& into ) {

	into.add ( "space_vectors_measure_and_combine", space_vectors_measure_and_combine );
	into.add ( "space_matrices_follow_the_conventions", space_matrices_follow_the_conventions );
	into.add ( "space_matrices_invert", space_matrices_invert );
	into.add ( "space_quaternions_rotate_like_matrices", space_quaternions_rotate_like_matrices );
	into.add ( "space_euler_angles_turn_yaw_pitch_roll", space_euler_angles_turn_yaw_pitch_roll );
	into.add ( "space_transforms_match_their_matrices", space_transforms_match_their_matrices );
	into.add ( "space_math_keeps_its_bits", space_math_keeps_its_bits );
	into.add ( "space_positions_stay_precise_far_away", space_positions_stay_precise_far_away );
	into.add ( "wide_math_matches_one_at_a_time", wide_math_matches_one_at_a_time );
	into.add ( "fixed_point_rounds_like_exact_arithmetic", fixed_point_rounds_like_exact_arithmetic );

}