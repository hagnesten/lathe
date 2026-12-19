#include "animation/rigs/rigs.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"

double animation::rigs_area ( const rig_part& one ) {

	return stock::max ( 0.0, one.right - one.left ) * stock::max ( 0.0, one.top - one.bottom );

}

double animation::rigs_overlap ( const rig_part& a, const rig_part& b ) {

	double wide = stock::min ( a.right, b.right ) - stock::max ( a.left, b.left );
	double high = stock::min ( a.top, b.top ) - stock::max ( a.bottom, b.bottom );

	return wide > 0.0 && high > 0.0 ? wide * high : 0.0;

}

double animation::rigs_gap ( const rig_part& a, const rig_part& b ) {

	double across = stock::max ( 0.0, stock::max ( a.left - b.right, b.left - a.right ) );
	double up = stock::max ( 0.0, stock::max ( a.bottom - b.top, b.bottom - a.top ) );

	return stock::sqrt ( across * across + up * up );

}

void animation::rigs_hang ( rig_part& one, const rig_part& parent ) {

	bool upright = one.top - one.bottom >= one.right - one.left;
	double low = upright ? one.bottom : one.left;
	double high = upright ? one.top : one.right;
	double middle = ( low + high ) * 0.5;
	double across = upright ? ( one.left + one.right ) * 0.5 : ( one.bottom + one.top ) * 0.5;
	rig_part first = one;
	rig_part second = one;

	if ( upright ) {

		first.top = middle;
		second.bottom = middle;

	} else {

		first.right = middle;
		second.left = middle;

	}

	double low_share = rigs_overlap ( first, parent );
	double high_share = rigs_overlap ( second, parent );
	double parent_middle = upright ? ( parent.bottom + parent.top ) * 0.5 : ( parent.left + parent.right ) * 0.5;
	bool at_high = false;

	if ( low_share > 0.0 || high_share > 0.0 ) {

		double slack = stock::max ( low_share, high_share ) * 0.01;

		if ( stock::abs ( low_share - high_share ) > slack )
			at_high = high_share > low_share;
		else
			at_high = upright ? true : parent_middle > middle;

	} else {

		at_high = parent_middle > middle;

	}

	double joint = at_high ? high : low;
	double span_low = upright ? stock::max ( one.bottom, parent.bottom ) : stock::max ( one.left, parent.left );
	double span_high = upright ? stock::min ( one.top, parent.top ) : stock::min ( one.right, parent.right );

	if ( span_high > span_low && span_high - span_low < ( high - low ) * 0.5 )
		joint = ( span_low + span_high ) * 0.5;

	double end = at_high ? low : high;

	one.joint_x = upright ? across : joint;
	one.joint_y = upright ? joint : across;
	one.tip_x = upright ? across : end;
	one.tip_y = upright ? end : across;
	one.length = stock::max ( stock::abs ( end - joint ), RIGS_SHORTEST );
	one.angle = stock::atan2 ( one.tip_y - one.joint_y, one.tip_x - one.joint_x );

}

bool animation::rigs_plan ( stock::list < rig_part >& parts ) {

	int32_t count = parts.count ( );
	stock::list < int32_t > order;

	if ( count < 1 || count > RIGS_PARTS_MOST )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		order.push ( i );

	for ( int32_t i = 1; i < count; i++ ) {

		for ( int32_t j = i; j > 0; j-- ) {

			if ( !( rigs_area ( parts [ order [ j ] ] ) > rigs_area ( parts [ order [ j - 1 ] ] ) ) )
				break;

			int32_t moved = order [ j ];

			order [ j ] = order [ j - 1 ];
			order [ j - 1 ] = moved;

		}

	}

	for ( int32_t k = 0; k < count; k++ ) {

		rig_part& one = parts [ order [ k ] ];

		one.rank = k;

		if ( k == 0 ) {

			one.parent = -1;
			one.joint_x = ( one.left + one.right ) * 0.5;
			one.joint_y = one.bottom;
			one.tip_x = one.joint_x;
			one.tip_y = one.top;
			one.length = stock::max ( one.top - one.bottom, RIGS_SHORTEST );
			one.angle = 1.57079632679489661923;

			continue;

		}

		int32_t best = order [ 0 ];
		double best_overlap = -1.0;
		double best_gap = 1.0e300;

		for ( int32_t c = 0; c < k; c++ ) {

			const rig_part& other = parts [ order [ c ] ];
			double overlap = rigs_overlap ( one, other );
			double gap = rigs_gap ( one, other );

			if ( overlap > best_overlap || ( overlap == 0.0 && best_overlap == 0.0 && gap < best_gap ) ) {

				best = order [ c ];
				best_overlap = overlap;
				best_gap = gap;

			}

		}

		one.parent = best;
		rigs_hang ( one, parts [ best ] );

	}

	return true;

}