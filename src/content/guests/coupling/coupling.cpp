#include "content/guests/coupling/coupling.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

content::guest_joint content::coupling_kind ( const guest_part& part ) {

	const char* names [ 14 ] = { "HingeJoint", "FixedJoint", "SpringJoint", "CharacterJoint", "ConfigurableJoint", "HingeJoint2D", "FixedJoint2D", "SpringJoint2D", "DistanceJoint2D", "SliderJoint2D", "WheelJoint2D", "FrictionJoint2D", "RelativeJoint2D", "TargetJoint2D" };

	if ( !part.from )
		return guest_joint::NONE;

	stock::text name = sheets_key ( *part.from, part.node );

	for ( int32_t i = 0; i < 14; i++ )
		if ( name == names [ i ] )
			return static_cast < guest_joint > ( i + 1 );

	return guest_joint::NONE;

}

void content::coupling_put ( guest_turn& turn, const guest_stand& stand, uint64_t key ) {

	bool taken = false;

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];
		guest_joint kind = coupling_kind ( part );
		bool flat = kind >= guest_joint::FLAT_HINGE;
		uint64_t to = 0;

		if ( kind == guest_joint::NONE || ( flat && casting_whole ( part, "m_Enabled", nullptr, 1 ) == 0 ) )
			continue;

		if ( !coupling_to ( turn, part, flat, to ) ) {

			turning_left ( turn.tally, stock::text ( "joints to a body that is not there" ) );
			continue;

		}

		uint64_t made = taken ? turning_key ( turn, part.id, 5 ) : key;

		if ( taken )
			turning_entity ( turn, made, stock::text ( "Joint" ), key, 0 );

		if ( taken && ( kind != guest_joint::FLAT_WHEEL || to == 0 ) ) {

			turning_field ( turn, made, flat ? "joint_2d.body" : "joint_3d.body" );
			turn.out.out.add ( " @" ).natural ( key ).letter ( '\n' );

		}

		if ( kind == guest_joint::FLAT_WHEEL && to != 0 ) {

			turning_field ( turn, made, "joint_2d.body" );
			turn.out.out.add ( " @" ).natural ( to ).letter ( '\n' );
			to = key;

		}

		if ( to != 0 ) {

			turning_field ( turn, made, flat ? "joint_2d.to" : "joint_3d.to" );
			turn.out.out.add ( " @" ).natural ( to ).letter ( '\n' );

		}

		turning_truth ( turn, made, flat ? "joint_2d.collide" : "joint_3d.collide", casting_whole ( part, "m_EnableCollision", nullptr, 0 ) != 0 );
		turning_number ( turn, made, flat ? "joint_2d.strength" : "joint_3d.strength", coupling_strength ( part, "m_BreakForce" ) );
		turning_number ( turn, made, flat ? "joint_2d.turn_strength" : "joint_3d.turn_strength", coupling_strength ( part, "m_BreakTorque" ) );

		if ( flat )
			coupling_flat ( turn, part, kind, made );
		else
			coupling_deep ( turn, part, kind, made );

		taken = true;

	}

}

bool content::coupling_to ( guest_turn& turn, const guest_part& part, bool flat, uint64_t& to ) {

	guest_link link = casting_points ( turn.cast, part, flat ? "m_ConnectedRigidBody" : "m_ConnectedBody" );
	const guest_part* body = link.file == 0 ? nullptr : casting_part ( turn.cast, link.file );

	to = 0;

	if ( link.file == 0 )
		return true;

	if ( !body || body->type != ( flat ? COUPLING_FLAT_BODY : COUPLING_BODY ) || !turning_stands ( turn, body->owner ) )
		return false;

	to = turning_key ( turn, body->owner, 0 );

	return true;

}

bool content::coupling_joined ( const guest_turn& turn, const guest_part& part ) {

	return casting_points ( turn.cast, part, "m_ConnectedRigidBody" ).file != 0;

}

double content::coupling_strength ( const guest_part& part, const char* field ) {

	double value = casting_real ( part, field, nullptr, 0.0 );

	return value > 0.0 && value < COUPLING_ENDLESS ? value : 0.0;

}

double content::coupling_mass ( const guest_turn& turn, const guest_part& part ) {

	const int32_t* stand = turn.stand_at.find ( part.owner );

	for ( int32_t i = 0; stand && i < turn.stands [ *stand ].others.count ( ); i++ ) {

		const guest_part& one = turn.cast.parts [ turn.stands [ *stand ].others [ i ] ];

		if ( one.type == COUPLING_BODY )
			return stock::max ( casting_real ( one, "m_Mass", nullptr, 1.0 ), 0.000001 );

	}

	return 1.0;

}

void content::coupling_vector ( guest_turn& turn, const guest_part& part, const char* from, uint64_t key, const char* to, bool axis ) {

	double x = casting_real ( part, from, "x", 0.0 );
	double y = casting_real ( part, from, "y", 0.0 );
	double z = casting_real ( part, from, "z", 0.0 );
	const double values [ 3 ] = { axis ? -x : x, axis ? -y : y, axis ? z : -z };

	if ( !axis || x != 0.0 || y != 0.0 || z != 0.0 )
		turning_numbers ( turn, key, to, values, 3 );

}

void content::coupling_range ( guest_turn& turn, uint64_t key, const char* kind, double least, double most, bool turned ) {

	turning_truth ( turn, key, turning_name ( kind, "limited" ).get ( ), true );
	turning_number ( turn, key, turning_name ( kind, "lower" ).get ( ), turned ? -stock::max ( least, most ) : stock::min ( least, most ) );
	turning_number ( turn, key, turning_name ( kind, "upper" ).get ( ), turned ? -stock::min ( least, most ) : stock::max ( least, most ) );

}

void content::coupling_deep ( guest_turn& turn, const guest_part& part, guest_joint kind, uint64_t key ) {

	const double kinds [ 6 ] = { 0.0, 1.0, 0.0, 5.0, 6.0, 10.0 };

	turning_number ( turn, key, "joint_3d.kind", kinds [ static_cast < int32_t > ( kind ) ] );
	coupling_vector ( turn, part, "m_Anchor", key, "joint_3d.anchor", false );

	if ( kind == guest_joint::HINGE || kind == guest_joint::CHARACTER || kind == guest_joint::FREE )
		coupling_vector ( turn, part, "m_Axis", key, "joint_3d.axis", true );

	if ( kind == guest_joint::HINGE ) {

		if ( casting_whole ( part, "m_UseMotor", nullptr, 0 ) != 0 ) {

			turning_truth ( turn, key, "joint_3d.motor", true );
			turning_number ( turn, key, "joint_3d.motor_speed", casting_real ( part, "m_Motor", "targetVelocity", 0.0 ) );
			turning_number ( turn, key, "joint_3d.motor_strength", stock::min ( casting_real ( part, "m_Motor", "force", 0.0 ), COUPLING_ENDLESS ) );

		}

		if ( casting_whole ( part, "m_UseLimits", nullptr, 0 ) != 0 )
			coupling_range ( turn, key, "joint_3d", casting_real ( part, "m_Limits", "min", 0.0 ), casting_real ( part, "m_Limits", "max", 0.0 ), false );

		if ( casting_whole ( part, "m_UseSpring", nullptr, 0 ) != 0 )
			turning_left ( turn.tally, stock::text ( "springs of hinges" ) );

	} else if ( kind == guest_joint::SPRING ) {

		double mass = coupling_mass ( turn, part );
		double stiff = stock::max ( casting_real ( part, "m_Spring", nullptr, 10.0 ), 0.0 );

		coupling_vector ( turn, part, "m_ConnectedAnchor", key, "joint_3d.far_end", false );
		turning_number ( turn, key, "joint_3d.hertz", stock::sqrt ( stiff / mass ) / stock::tau );
		turning_number ( turn, key, "joint_3d.damping", stiff > 0.0 ? casting_real ( part, "m_Damper", nullptr, 0.2 ) / ( 2.0 * stock::sqrt ( stiff * mass ) ) : 1.0 );

	} else if ( kind == guest_joint::CHARACTER ) {

		const double swing [ 2 ] = { casting_real ( part, "m_Swing1Limit", "limit", 40.0 ), casting_real ( part, "m_Swing2Limit", "limit", 40.0 ) };

		coupling_vector ( turn, part, "m_SwingAxis", key, "joint_3d.side", true );
		coupling_range ( turn, key, "joint_3d", casting_real ( part, "m_LowTwistLimit", "limit", -20.0 ), casting_real ( part, "m_HighTwistLimit", "limit", 70.0 ), false );
		turning_numbers ( turn, key, "joint_3d.swing", swing, 2 );

	} else if ( kind == guest_joint::FREE )
		coupling_axes ( turn, part, key );

}

void content::coupling_axes ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	const char* moves [ 3 ] = { "m_YMotion", "m_ZMotion", "m_XMotion" };
	const char* turns [ 3 ] = { "m_AngularYMotion", "m_AngularZMotion", "m_AngularXMotion" };
	const char* move_names [ 3 ] = { "joint_axes_3d.move_side", "joint_axes_3d.move_across", "joint_axes_3d.move_along" };
	const char* turn_names [ 3 ] = { "joint_axes_3d.turn_side", "joint_axes_3d.turn_across", "joint_axes_3d.turn_along" };
	const char* drives [ 6 ] = { "m_XDrive", "m_YDrive", "m_ZDrive", "m_AngularXDrive", "m_AngularYZDrive", "m_SlerpDrive" };
	const double holds [ 3 ] = { 2.0, 1.0, 0.0 };
	const double swing [ 2 ] = { casting_real ( part, "m_AngularYLimit", "limit", 0.0 ), casting_real ( part, "m_AngularZLimit", "limit", 0.0 ) };
	double reach = stock::max ( casting_real ( part, "m_LinearLimit", "limit", 0.0 ), 0.0 );
	const double least [ 3 ] = { -reach, -reach, -reach };
	const double most [ 3 ] = { reach, reach, reach };

	coupling_vector ( turn, part, "m_SecondaryAxis", key, "joint_3d.side", true );

	for ( int32_t i = 0; i < 3; i++ ) {

		turning_number ( turn, key, move_names [ i ], holds [ stock::clamp < int64_t > ( casting_whole ( part, moves [ i ], nullptr, 2 ), 0, 2 ) ] );
		turning_number ( turn, key, turn_names [ i ], holds [ stock::clamp < int64_t > ( casting_whole ( part, turns [ i ], nullptr, 2 ), 0, 2 ) ] );

	}

	turning_numbers ( turn, key, "joint_axes_3d.lower", least, 3 );
	turning_numbers ( turn, key, "joint_axes_3d.upper", most, 3 );
	turning_numbers ( turn, key, "joint_3d.swing", swing, 2 );
	coupling_range ( turn, key, "joint_3d", casting_real ( part, "m_LowAngularXLimit", "limit", 0.0 ), casting_real ( part, "m_HighAngularXLimit", "limit", 0.0 ), false );

	for ( const char* one : drives ) {

		if ( casting_real ( part, one, "positionSpring", 0.0 ) <= 0.0 && casting_real ( part, one, "positionDamper", 0.0 ) <= 0.0 )
			continue;

		turning_left ( turn.tally, stock::text ( "drives of configurable joints" ) );

		return;

	}

}

void content::coupling_flat ( guest_turn& turn, const guest_part& part, guest_joint kind, uint64_t key ) {

	const double kinds [ 9 ] = { 1.0, 0.0, 4.0, 3.0, 2.0, 6.0, 8.0, 9.0, 7.0 };
	bool relative = kind == guest_joint::FLAT_RELATIVE;
	bool motor = casting_whole ( part, "m_UseMotor", nullptr, 0 ) != 0;
	bool limits = casting_whole ( part, "m_UseLimits", nullptr, 0 ) != 0;
	double way = turn.mirrored ? 1.0 : -1.0;

	turning_number ( turn, key, "joint_2d.kind", kinds [ static_cast < int32_t > ( kind ) - static_cast < int32_t > ( guest_joint::FLAT_HINGE ) ] );
	coupling_flat_vector ( turn, part, "m_Anchor", key, "joint_2d.anchor", true );

	if ( kind == guest_joint::FLAT_SPRING || kind == guest_joint::FLAT_DISTANCE )
		coupling_flat_vector ( turn, part, "m_ConnectedAnchor", key, "joint_2d.far_end", false );

	if ( kind == guest_joint::FLAT_TARGET )
		coupling_flat_vector ( turn, part, "m_Target", key, "joint_2d.far_end", false );

	if ( relative ) {

		coupling_flat_vector ( turn, part, "m_LinearOffset", key, "joint_2d.far_end", false );
		turning_number ( turn, key, "joint_2d.angle", casting_real ( part, "m_AngularOffset", nullptr, 0.0 ) );

	}

	if ( kind == guest_joint::FLAT_SPRING || kind == guest_joint::FLAT_DISTANCE ) {

		bool own = casting_whole ( part, "m_AutoConfigureDistance", nullptr, 0 ) != 0;

		turning_number ( turn, key, "joint_2d.length", own ? -1.0 : stock::max ( casting_real ( part, "m_Distance", nullptr, 1.0 ), 0.0 ) );

	}

	if ( kind == guest_joint::FLAT_DISTANCE && casting_whole ( part, "m_MaxDistanceOnly", nullptr, 0 ) != 0 )
		turning_left ( turn.tally, stock::text ( "2D distance joints that only pull, which hold their length" ) );

	if ( kind == guest_joint::FLAT_SPRING || kind == guest_joint::FLAT_TARGET ) {

		turning_number ( turn, key, "joint_2d.hertz", casting_real ( part, "m_Frequency", nullptr, kind == guest_joint::FLAT_TARGET ? 5.0 : 1.0 ) );
		turning_number ( turn, key, "joint_2d.damping", casting_real ( part, "m_DampingRatio", nullptr, kind == guest_joint::FLAT_TARGET ? 1.0 : 0.0 ) );

	}

	if ( kind == guest_joint::FLAT_SLIDER || kind == guest_joint::FLAT_WHEEL ) {

		double angle = kind == guest_joint::FLAT_WHEEL ? casting_real ( part, "m_Suspension", "m_Angle", 90.0 ) : casting_real ( part, "m_Angle", nullptr, 0.0 );
		const double axis [ 2 ] = { stock::cos ( stock::radians ( angle ) ) * ( turn.mirrored ? -1.0 : 1.0 ), stock::sin ( stock::radians ( angle ) ) };

		turning_numbers ( turn, key, "joint_2d.axis", axis, 2 );
		way = kind == guest_joint::FLAT_SLIDER ? -1.0 : coupling_joined ( turn, part ) ? -way : way;

	}

	if ( kind == guest_joint::FLAT_WHEEL ) {

		turning_number ( turn, key, "joint_2d.hertz", casting_real ( part, "m_Suspension", "m_Frequency", 2.0 ) );
		turning_number ( turn, key, "joint_2d.damping", casting_real ( part, "m_Suspension", "m_DampingRatio", 0.7 ) );

	}

	if ( kind == guest_joint::FLAT_FRICTION || relative || kind == guest_joint::FLAT_TARGET )
		turning_number ( turn, key, "joint_2d.motor_strength", stock::min ( casting_real ( part, "m_MaxForce", nullptr, kind == guest_joint::FLAT_FRICTION ? 1.0 : 10000.0 ), COUPLING_ENDLESS ) );

	if ( kind == guest_joint::FLAT_FRICTION || relative )
		turning_number ( turn, key, "joint_2d.turn_most", stock::min ( casting_real ( part, "m_MaxTorque", nullptr, kind == guest_joint::FLAT_FRICTION ? 1.0 : 10000.0 ), COUPLING_ENDLESS ) );

	if ( motor ) {

		turning_truth ( turn, key, "joint_2d.motor", true );
		turning_number ( turn, key, "joint_2d.motor_speed", casting_real ( part, "m_Motor", "m_MotorSpeed", 0.0 ) * way );
		turning_number ( turn, key, "joint_2d.motor_strength", stock::min ( casting_real ( part, "m_Motor", "m_MaximumMotorForce", 10000.0 ), COUPLING_ENDLESS ) );

	}

	if ( limits && kind == guest_joint::FLAT_HINGE )
		coupling_range ( turn, key, "joint_2d", casting_real ( part, "m_AngleLimits", "m_LowerAngle", 0.0 ), casting_real ( part, "m_AngleLimits", "m_UpperAngle", 359.0 ), way < 0.0 );

	if ( limits && kind == guest_joint::FLAT_SLIDER )
		coupling_range ( turn, key, "joint_2d", casting_real ( part, "m_TranslationLimits", "m_LowerTranslation", 0.0 ), casting_real ( part, "m_TranslationLimits", "m_UpperTranslation", 0.0 ), true );

}

void content::coupling_flat_vector ( guest_turn& turn, const guest_part& part, const char* from, uint64_t key, const char* to, bool local ) {

	const double values [ 2 ] = { casting_real ( part, from, "x", 0.0 ) * ( local && turn.mirrored ? -1.0 : 1.0 ), casting_real ( part, from, "y", 0.0 ) };

	turning_numbers ( turn, key, to, values, 2 );

}