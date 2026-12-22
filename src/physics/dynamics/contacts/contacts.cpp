#include "physics/dynamics/contacts/contacts.h"
#include "stock/math/scalar/scalar.h"

void physics::contacts_mix ( contact& one, const shape& a, const shape& b ) {

	one.friction = stock::sqrt ( stock::max ( a.friction, 0.0f ) * stock::max ( b.friction, 0.0f ) );
	one.restitution = stock::max ( a.restitution, b.restitution );

}

void physics::contacts_remember ( contact& one, const contact& before ) {

	for ( int32_t k = 0; k < one.found.count; k++ ) {

		manifold_point& point = one.found.points [ k ];

		for ( int32_t o = 0; o < before.found.count; o++ ) {

			const manifold_point& old = before.found.points [ o ];

			if ( old.id != point.id )
				continue;

			point.normal_impulse = old.normal_impulse;
			point.tangent_impulse [ 0 ] = old.tangent_impulse [ 0 ];
			point.tangent_impulse [ 1 ] = old.tangent_impulse [ 1 ];

			break;

		}

	}

}