#include "animation/skeletal/leaning/leaning.h"
#include "stock/math/scalar/scalar.h"

bool animation::leaning_solve ( const skeleton& bones, pose& posed, int32_t hips, const stock::list < limb_goal >& goals ) {

	stock::list < stock::transform > places;
	stock::list < leaning_reach > reaches;
	stock::list < leaning_joint > trunk;
	float pulls [ LEANING_ROWS_MOST ] = { };

	if ( hips < 0 || hips >= bones.joints.count ( ) || !skeletons_fits ( bones, posed ) )
		return false;

	skeletons_places ( bones, posed, places );
	leaning_gather ( bones, places, hips, goals, reaches );

	if ( reaches.empty ( ) )
		return false;

	leaning_trunk ( bones, posed, hips, goals, reaches, trunk );

	stock::vector3 middle = leaning_middle ( places, hips, reaches );
	stock::vector3 start = places [ hips ].position;

	for ( int32_t round = 0; round < LEANING_ROUNDS; round++ )
		if ( !leaning_round ( bones, posed, hips, start, middle, trunk, reaches, pulls ) )
			break;

	for ( const leaning_reach& reach : reaches ) {

		if ( reach.limb )
			limbs_two_bone ( bones, posed, reach.end, reach.target, reach.pole, 1.0f );

		int32_t parent = bones.joints [ reach.end ].parent;

		skeletons_places ( bones, posed, places );

		if ( parent >= 0 )
			posed.locals [ reach.end ].rotation = stock::normalize ( stock::conjugate ( places [ parent ].rotation ) * reach.turn );

	}

	return true;

}

bool animation::leaning_limb ( const skeleton& bones, int32_t hips, int32_t end ) {

	int32_t middle = bones.joints [ end ].parent;
	int32_t top = middle >= 0 ? bones.joints [ middle ].parent : -1;
	int32_t branches [ 2 ] = { };

	if ( top < 0 || middle == hips || top == hips || !skeletons_above ( bones, hips, top ) )
		return false;

	for ( int32_t j = 0; j < bones.joints.count ( ); j++ ) {

		int32_t parent = bones.joints [ j ].parent;
		int32_t above = parent >= 0 ? bones.joints [ parent ].parent : -1;

		if ( above != middle && above != top )
			continue;

		bool first = true;

		for ( int32_t k = 0; k < j; k++ )
			first = first && bones.joints [ k ].parent != parent;

		if ( first )
			branches [ above == top ? 1 : 0 ]++;

	}

	return branches [ 0 ] <= 1 && branches [ 1 ] <= 1;

}

stock::vector3 animation::leaning_bend ( const skeleton& bones, const stock::list < stock::transform >& places, int32_t end, stock::vector3 otherwise ) {

	int32_t middle = bones.joints [ end ].parent;
	int32_t top = middle >= 0 ? bones.joints [ middle ].parent : -1;

	if ( top < 0 )
		return otherwise;

	stock::vector3 along = places [ end ].position - places [ top ].position;
	stock::vector3 side = places [ middle ].position - places [ top ].position;
	float far = stock::length ( along );

	if ( far > LIMBS_SHORTEST )
		side = side - along * ( stock::dot ( side, along ) / ( far * far ) );

	return stock::length ( side ) > far * LEANING_BENT ? side : otherwise;

}

void animation::leaning_gather ( const skeleton& bones, const stock::list < stock::transform >& places, int32_t hips, const stock::list < limb_goal >& goals, stock::list < leaning_reach >& out ) {

	const stock::vector3 back = { 0.0f, -0.3f, -1.0f };

	for ( const limb_goal& goal : goals ) {

		leaning_reach made;
		bool known = goal.joint < 0 || goal.joint >= bones.joints.count ( ) || goal.joint == hips || !skeletons_above ( bones, hips, goal.joint );

		for ( const leaning_reach& other : out )
			known = known || other.end == goal.joint;

		if ( known || out.count ( ) >= LEANING_GOALS_MOST )
			continue;

		stock::vector3 here = places [ goal.joint ].position;

		made.end = goal.joint;
		made.top = goal.joint;
		made.held = goal.kind == LIMBS_HOLD;
		made.turn = places [ goal.joint ].rotation;
		made.target = made.held ? here : here + ( goal.target - here ) * stock::clamp ( goal.weight, 0.0f, 1.0f );
		made.limb = leaning_limb ( bones, hips, goal.joint );

		if ( made.limb ) {

			int32_t between = bones.joints [ goal.joint ].parent;

			made.top = bones.joints [ between ].parent;

			float upper = stock::length ( places [ between ].position - places [ made.top ].position );
			float lower = stock::length ( here - places [ between ].position );
			float now = stock::length ( here - places [ made.top ].position );

			made.most = stock::max ( now, ( upper + lower ) * ( made.held ? LEANING_STAND : LEANING_COMFORT ) );
			made.least = stock::min ( now, stock::abs ( upper - lower ) + ( upper + lower ) * LEANING_FOLD );
			made.pole = stock::length_squared ( goal.pole ) > LIMBS_SHORTEST ? goal.pole : leaning_bend ( bones, places, goal.joint, back );

		}

		out.push ( made );

	}

}

void animation::leaning_trunk ( const skeleton& bones, const pose& posed, int32_t hips, const stock::list < limb_goal >& goals, const stock::list < leaning_reach >& reaches, stock::list < leaning_joint >& out ) {

	float limit = 0.0f;

	for ( const limb_goal& goal : goals )
		limit = stock::max ( limit, goal.limit );

	for ( int32_t j = 0; j < bones.joints.count ( ); j++ ) {

		leaning_joint made;

		made.joint = j;
		made.before = posed.locals [ j ].rotation;

		for ( const leaning_reach& reach : reaches )
			if ( j != reach.top && ( j == hips || skeletons_above ( bones, j, reach.top ) ) )
				made.under++;

		if ( made.under == 0 || ( j != hips && !skeletons_above ( bones, hips, j ) ) )
			continue;

		bool side = made.under == 1 && reaches.count ( ) > 1 && j != hips;

		made.give = j == hips ? LEANING_HIPS_TURN : side ? LEANING_SIDE_TURN : 1.0f;
		made.limit = limit > 0.0f ? limit : side ? LEANING_SIDE_LIMIT : LEANING_LIMIT;
		out.push ( made );

	}

}

stock::vector3 animation::leaning_middle ( const stock::list < stock::transform >& places, int32_t hips, const stock::list < leaning_reach >& reaches ) {

	stock::vector3 sum = places [ hips ].position;

	for ( const leaning_reach& reach : reaches )
		sum = sum + places [ reach.top ].position;

	return sum / static_cast < float > ( reaches.count ( ) + 1 );

}

void animation::leaning_rows ( const stock::list < stock::transform >& places, stock::vector3 off, const stock::list < leaning_reach >& reaches, stock::list < leaning_row >& out ) {

	out.clear ( );

	for ( int32_t r = 0; r < reaches.count ( ); r++ ) {

		const leaning_reach& reach = reaches [ r ];
		stock::vector3 toward = reach.target - places [ reach.top ].position;
		float far = stock::length ( toward );
		leaning_row row;
		bool folded = far * 2.0f < reach.least + reach.most;

		row.reach = r;
		row.most = reach.held ? LEANING_HOLD_MOST : LEANING_PULL_MOST;

		if ( !reach.limb ) {

			row.least = -row.most;
			row.along = { 1.0f, 0.0f, 0.0f };
			row.wrong = toward.x;
			out.push ( row );
			row.along = { 0.0f, 1.0f, 0.0f };
			row.wrong = toward.y;
			out.push ( row );
			row.along = { 0.0f, 0.0f, 1.0f };
			row.wrong = toward.z;
			out.push ( row );

			continue;

		}

		row.along = far < LIMBS_SHORTEST ? stock::vector3 { 0.0f, 1.0f, 0.0f } : toward / ( folded ? -far : far );
		row.wrong = folded ? reach.least - far : far - reach.most;
		out.push ( row );

	}

	for ( int32_t a = 0; a < 2; a++ ) {

		leaning_row row;

		row.along = a == 0 ? stock::vector3 { 1.0f, 0.0f, 0.0f } : stock::vector3 { 0.0f, 0.0f, 1.0f };
		row.wrong = stock::dot ( off, row.along );
		row.soft = LEANING_BALANCE;
		row.least = -LEANING_HOLD_MOST;
		row.most = LEANING_HOLD_MOST;
		out.push ( row );

	}

}

stock::vector3 animation::leaning_lever ( const skeleton& bones, const stock::list < stock::transform >& places, const stock::list < leaning_reach >& reaches, const leaning_row& row, int32_t hips, int32_t joint ) {

	stock::vector3 sum;

	for ( int32_t r = 0; r < reaches.count ( ); r++ )
		if ( ( row.reach < 0 || row.reach == r ) && joint != reaches [ r ].top && ( joint == hips || skeletons_above ( bones, joint, reaches [ r ].top ) ) )
			sum = sum + stock::cross ( places [ reaches [ r ].top ].position - places [ joint ].position, row.along );

	return row.reach < 0 ? sum / static_cast < float > ( reaches.count ( ) + 1 ) : sum;

}

void animation::leaning_settle ( const float* sums, const stock::list < leaning_row >& rows, float* pulls ) {

	for ( int32_t sweep = 0; sweep < LEANING_SWEEPS; sweep++ ) {

		for ( int32_t r = 0; r < rows.count ( ); r++ ) {

			float left = rows [ r ].wrong;

			for ( int32_t k = 0; k < rows.count ( ); k++ )
				left -= k == r ? 0.0f : sums [ r * LEANING_ROWS_MOST + k ] * pulls [ k ];

			pulls [ r ] = stock::clamp ( left / sums [ r * LEANING_ROWS_MOST + r ], rows [ r ].least, rows [ r ].most );

		}

	}

}

float animation::leaning_strain ( const skeleton& bones, const stock::list < stock::transform >& places, const stock::list < leaning_reach >& reaches, const stock::list < leaning_row >& rows, const float* pulls, int32_t hips, int32_t joint ) {

	float sum = 0.0f;

	for ( int32_t a = 0; a < rows.count ( ); a++ ) {

		for ( int32_t r = 0; r < reaches.count ( ); r++ ) {

			const leaning_reach& reach = reaches [ r ];

			if ( ( rows [ a ].reach >= 0 && rows [ a ].reach != r ) || joint == reach.top || ( joint != hips && !skeletons_above ( bones, joint, reach.top ) ) )
				continue;

			float arm = stock::length ( places [ reach.top ].position - places [ joint ].position );
			float far = stock::max ( stock::length ( reach.target - places [ reach.top ].position ), LEANING_CLOSE );
			float pull = stock::abs ( pulls [ a ] );

			sum += rows [ a ].reach < 0 ? pull * arm / static_cast < float > ( reaches.count ( ) + 1 ) : pull * ( arm + ( reach.limb ? arm * arm / far : 0.0f ) );

		}

	}

	return sum * LEANING_STRAIN;

}

bool animation::leaning_round ( const skeleton& bones, pose& posed, int32_t hips, stock::vector3 start, stock::vector3 middle, const stock::list < leaning_joint >& trunk, const stock::list < leaning_reach >& reaches, float* pulls ) {

	const stock::vector3 free = { LEANING_HIPS_ACROSS, LEANING_HIPS_DOWN, LEANING_HIPS_ACROSS };
	float strain = 0.0f;
	stock::list < stock::transform > places;
	stock::list < leaning_row > rows;
	stock::list < stock::vector3 > levers;
	float sums [ LEANING_ROWS_MOST * LEANING_ROWS_MOST ] = { };
	stock::list < float > gives;
	stock::list < stock::vector3 > turned;

	skeletons_places ( bones, posed, places );
	leaning_rows ( places, middle - leaning_middle ( places, hips, reaches ), reaches, rows );

	for ( int32_t a = 0; a < rows.count ( ); a++ )
		if ( rows [ a ].reach >= 0 && reaches [ rows [ a ].reach ].limb )
			strain += stock::abs ( pulls [ a ] ) * LEANING_STRAIN / stock::max ( stock::length ( reaches [ rows [ a ].reach ].target - places [ reaches [ rows [ a ].reach ].top ].position ), LEANING_CLOSE );

	stock::vector3 slack = { 1.0f / ( 1.0f + strain * free.x ), 1.0f / ( 1.0f + strain * free.y ), 1.0f / ( 1.0f + strain * free.z ) };

	stock::vector3 give = free * slack;
	stock::vector3 gone = ( places [ hips ].position - start ) * slack;

	for ( const leaning_joint& one : trunk ) {

		stock::vector3 axis;
		float angle = 0.0f;

		stock::to_axis_angle ( stock::conjugate ( one.before ) * posed.locals [ one.joint ].rotation, axis, angle );

		float share = angle / one.limit;
		float room = stock::max ( 1.0f - share * share, LEANING_ROOM_LEAST );
		float back = room / ( 1.0f + share * share );

		float loose = one.give * room * back;
		float held = 1.0f / ( 1.0f + loose * leaning_strain ( bones, places, reaches, rows, pulls, hips, one.joint ) );

		gives.push ( loose * held );
		turned.push ( stock::rotate ( places [ one.joint ].rotation, axis * ( angle * back * held ) ) );

	}

	for ( const leaning_row& row : rows )
		for ( const leaning_joint& one : trunk )
			levers.push ( leaning_lever ( bones, places, reaches, row, hips, one.joint ) );

	for ( int32_t a = 0; a < rows.count ( ); a++ ) {

		rows [ a ].wrong += stock::dot ( rows [ a ].along, gone );

		for ( int32_t j = 0; j < trunk.count ( ); j++ )
			rows [ a ].wrong += stock::dot ( levers [ a * trunk.count ( ) + j ], turned [ j ] );

		for ( int32_t b = 0; b < rows.count ( ); b++ ) {

			float sum = stock::dot ( rows [ a ].along * give, rows [ b ].along ) + ( a == b ? rows [ a ].soft : 0.0f );

			for ( int32_t j = 0; j < trunk.count ( ); j++ )
				sum += stock::dot ( levers [ a * trunk.count ( ) + j ], levers [ b * trunk.count ( ) + j ] ) * gives [ j ];

			sums [ a * LEANING_ROWS_MOST + b ] = sum;

		}

	}

	leaning_settle ( sums, rows, pulls );

	stock::vector3 moved = -gone;
	stock::list < stock::vector3 > turns;
	float most = 0.0f;

	for ( int32_t a = 0; a < rows.count ( ); a++ )
		moved = moved + rows [ a ].along * give * pulls [ a ];

	for ( int32_t j = 0; j < trunk.count ( ); j++ ) {

		stock::vector3 turn = -turned [ j ];

		for ( int32_t a = 0; a < rows.count ( ); a++ )
			turn = turn + levers [ a * trunk.count ( ) + j ] * ( pulls [ a ] * gives [ j ] );

		most = stock::max ( most, stock::length ( turn ) );
		turns.push ( turn );

	}

	if ( stock::max ( most, stock::length ( moved ) ) < LEANING_NEAR )
		return false;

	float share = stock::min ( LEANING_EASE, stock::min ( LEANING_STEP / stock::max ( most, LEANING_STEP ), LEANING_MOVE / stock::max ( stock::length ( moved ), LEANING_MOVE ) ) );

	for ( int32_t j = 0; j < trunk.count ( ); j++ ) {

		float angle = stock::length ( turns [ j ] );
		const leaning_joint& one = trunk [ j ];

		if ( angle < LIMBS_SHORTEST )
			continue;

		limbs_turn ( bones, posed, places, one.joint, stock::axis_angle ( turns [ j ] / angle, angle * share ) );
		posed.locals [ one.joint ].rotation = stock::normalize ( one.before * limbs_clamp ( stock::conjugate ( one.before ) * posed.locals [ one.joint ].rotation, one.limit ) );

	}

	int32_t parent = bones.joints [ hips ].parent;
	stock::vector3 shift = moved * share;

	if ( parent >= 0 )
		shift = stock::rotate ( stock::conjugate ( places [ parent ].rotation ), shift ) / stock::max ( stock::abs ( places [ parent ].scale.y ), LIMBS_SHORTEST );

	posed.locals [ hips ].position = posed.locals [ hips ].position + shift;

	return true;

}