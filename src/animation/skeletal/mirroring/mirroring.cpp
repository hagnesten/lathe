#include "animation/skeletal/mirroring/mirroring.h"

stock::quaternion animation::mirroring_turn ( stock::quaternion turn ) {

	return { turn.x, -turn.y, -turn.z, turn.w };

}

void animation::mirroring_plan ( const skeleton& bones, const stock::list < stock::transform >& rest, const stock::list < int32_t >& partners, stock::list < mirror_link >& out ) {

	out.clear ( );
	out.reserve ( bones.joints.count ( ) );

	auto above = [ & ] ( int32_t joint ) {

		int32_t parent = bones.joints [ joint ].parent;

		return parent >= 0 ? rest [ parent ].rotation : stock::quaternion ( );

	};

	for ( int32_t j = 0; j < bones.joints.count ( ); j++ ) {

		mirror_link made;

		made.from = partners [ j ];
		made.rest = bones.joints [ j ].rest;

		if ( made.from >= 0 ) {

			made.from_rest = bones.joints [ made.from ].rest.position;
			made.before = stock::conjugate ( above ( j ) ) * mirroring_turn ( above ( made.from ) );
			made.after = mirroring_turn ( stock::conjugate ( rest [ made.from ].rotation ) ) * rest [ j ].rotation;

		}

		out.push ( made );

	}

}

void animation::mirroring_pose ( const stock::list < mirror_link >& plan, const pose& from, pose& out ) {

	out.locals.resize ( plan.count ( ) );
	out.weights = from.weights;

	for ( int32_t j = 0; j < plan.count ( ); j++ ) {

		const mirror_link& link = plan [ j ];

		out.locals [ j ] = link.rest;

		if ( link.from < 0 )
			continue;

		const stock::transform& given = from.locals [ link.from ];
		stock::vector3 moved = given.position - link.from_rest;

		moved.x = -moved.x;
		out.locals [ j ].position = link.rest.position + stock::rotate ( link.before, moved );
		out.locals [ j ].rotation = link.before * mirroring_turn ( given.rotation ) * link.after;
		out.locals [ j ].scale = given.scale;

	}

}