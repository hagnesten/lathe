#include "play/zones/zones.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/vectors/vectors.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/queries/queries.h"

float play::zones_share ( const lathe::zone_3d& zone, const world::placed_transform& placed, const stock::vector3d& at ) {

	float share = stock::clamp ( zone.share, 0.0f, 1.0f );

	if ( zone.shape == lathe::ZONE_3D_EVERYWHERE )
		return share;

	stock::vector3 away = stock::rotate ( stock::conjugate ( placed.rotation ), { static_cast < float > ( at.x - placed.position.x ), static_cast < float > ( at.y - placed.position.y ), static_cast < float > ( at.z - placed.position.z ) } );
	stock::vector3 half = { stock::abs ( zone.size.x * placed.scale.x ) * 0.5f, stock::abs ( zone.size.y * placed.scale.y ) * 0.5f, stock::abs ( zone.size.z * placed.scale.z ) * 0.5f };
	float outside = 0.0f;

	if ( zone.shape == lathe::ZONE_3D_BALL )
		outside = stock::max ( stock::length ( away ) - half.x, 0.0f );
	else
		outside = stock::length ( stock::vector3 { stock::max ( stock::abs ( away.x ) - half.x, 0.0f ), stock::max ( stock::abs ( away.y ) - half.y, 0.0f ), stock::max ( stock::abs ( away.z ) - half.z, 0.0f ) } );

	if ( outside <= 0.0f )
		return share;

	return zone.soft > outside ? share * ( 1.0f - outside / zone.soft ) : 0.0f;

}

int32_t play::zones_gather ( world::world& in, const stock::vector3d& at, zone_place* out ) {

	world::query_walk walk;
	world::query_chunk chunk;
	int32_t count = 0;

	while ( world::query_each ( in, in.types.zone_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count && count < ZONES_MOST; r++ ) {

			zone_place made;
			lathe::zone_3d zone;

			made.one = chunk.ids [ r ];
			world::cells_read ( in, made.one, in.types.zone_3d, zone );
			made.share = zones_share ( zone, drawing_place ( in, made.one ), at );

			if ( made.share <= 0.0f )
				continue;

			made.key = world::scene_key ( in, made.one );
			made.order = zone.order;

			int32_t place = count++;

			for ( ; place > 0 && ( out [ place - 1 ].order > made.order || ( out [ place - 1 ].order == made.order && out [ place - 1 ].key > made.key ) ); place-- )
				out [ place ] = out [ place - 1 ];

			out [ place ] = made;

		}

	}

	return count;

}

void play::zones_blend ( world::world& in, world::entity camera, drawing_eye& eye ) {

	zone_place zones [ ZONES_MOST ];
	int32_t count = zones_gather ( in, eye.place, zones );

	for ( int32_t i = 0; i < count; i++ ) {

		drawing_eye made = eye;

		if ( zones [ i ].one == camera )
			continue;

		drawing_look_read ( in, zones [ i ].one, made );
		zones_post ( eye.post, made.post, zones [ i ].share );

	}

}
void play::zones_numbers ( float* from, const float* to, int32_t count, float share ) {

	for ( int32_t i = 0; i < count; i++ )
		from [ i ] = share < 1.0f ? from [ i ] + ( to [ i ] - from [ i ] ) * share : to [ i ];

}

void play::zones_amount ( float& from, float to, float* others, const float* theirs, int32_t count, float share ) {

	if ( from <= 0.0f )
		zones_numbers ( others, theirs, count, 1.0f );
	else if ( to > 0.0f )
		zones_numbers ( others, theirs, count, share );

	zones_numbers ( &from, &to, 1, share );

}

void play::zones_grading ( graphics::grading_settings& from, const graphics::grading_settings& to, float share ) {

	bool later = share >= 0.5f;

	if ( from.table == to.table )
		zones_numbers ( &from.table_share, &to.table_share, 1, share );
	else if ( to.table.empty ( ) )
		from.table_share *= 1.0f - share;
	else if ( from.table.empty ( ) || later )
		from.table_share = to.table_share * share;
	else
		from.table_share *= 1.0f - share;

	if ( !to.table.empty ( ) && ( from.table.empty ( ) || later ) )
		from.table = to.table;

	zones_numbers ( &from.temperature, &to.temperature, 1, share );
	zones_numbers ( &from.tint, &to.tint, 1, share );
	zones_numbers ( from.mix [ 0 ], to.mix [ 0 ], 3, share );
	zones_numbers ( from.mix [ 1 ], to.mix [ 1 ], 3, share );
	zones_numbers ( from.mix [ 2 ], to.mix [ 2 ], 3, share );
	zones_numbers ( from.lift, to.lift, 3, share );
	zones_numbers ( from.gamma, to.gamma, 3, share );
	zones_numbers ( from.gain, to.gain, 3, share );
	zones_numbers ( from.dark, to.dark, 4, share );
	zones_numbers ( from.bright, to.bright, 4, share );
	zones_numbers ( &from.balance, &to.balance, 1, share );
	zones_numbers ( from.hues [ 0 ], to.hues [ 0 ], GRADING_HUES * 3, share );
	from.on = from.on || to.on;

}

void play::zones_post ( graphics::post_settings& from, const graphics::post_settings& to, float share ) {

	bool later = share >= 0.5f;

	zones_numbers ( &from.exposure, &to.exposure, 1, share );
	zones_numbers ( &from.bloom, &to.bloom, 1, share );
	zones_numbers ( &from.bloom_threshold, &to.bloom_threshold, 1, share );
	zones_numbers ( &from.bloom_spread, &to.bloom_spread, 1, share );
	zones_numbers ( from.bloom_tint, to.bloom_tint, 3, share );
	zones_numbers ( &from.dirt_strength, &to.dirt_strength, 1, share );
	zones_numbers ( &from.bloom_shape_size, &to.bloom_shape_size, 1, share );
	zones_numbers ( &from.vignette, &to.vignette, 1, share );
	zones_numbers ( &from.saturation, &to.saturation, 1, share );
	zones_numbers ( &from.contrast, &to.contrast, 1, share );
	zones_numbers ( &from.sharpness, &to.sharpness, 1, share );
	zones_amount ( from.grain, to.grain, &from.grain_size, &to.grain_size, 1, share );
	zones_numbers ( &from.eye.least, &to.eye.least, 1, share );
	zones_numbers ( &from.eye.most, &to.eye.most, 1, share );
	zones_numbers ( &from.eye.low_share, &to.eye.low_share, 1, share );
	zones_numbers ( &from.eye.high_share, &to.eye.high_share, 1, share );
	zones_numbers ( &from.eye.brighten, &to.eye.brighten, 1, share );
	zones_numbers ( &from.eye.darken, &to.eye.darken, 1, share );
	zones_numbers ( &from.eye.shadows, &to.eye.shadows, 1, share );
	zones_numbers ( &from.eye.highlights, &to.eye.highlights, 1, share );
	zones_numbers ( &from.eye.dim, &to.eye.dim, 1, share );
	zones_numbers ( &from.eye.bright, &to.eye.bright, 1, share );
	zones_numbers ( &from.eye.span, &to.eye.span, 1, share );
	zones_grading ( from.grading, to.grading, share );
	zones_numbers ( &from.lens.bend, &to.lens.bend, 1, share );
	zones_numbers ( &from.lens.wide, &to.lens.wide, 1, share );
	zones_numbers ( &from.lens.fringe, &to.lens.fringe, 1, share );
	from.lens.half_high = stock::max ( from.lens.half_high, to.lens.half_high );
	zones_amount ( from.focus.scale, to.focus.scale, &from.focus.distance, &to.focus.distance, 1, share );
	zones_amount ( from.motion.shutter, to.motion.shutter, &from.motion.camera, &to.motion.camera, 1, share );
	zones_amount ( from.crease.strength, to.crease.strength, &from.crease.reach, &to.crease.reach, 1, share );
	zones_numbers ( &from.crease.bounce, &to.crease.bounce, 1, share );
	zones_numbers ( &from.crease.rays_reach, &to.crease.rays_reach, 1, share );
	zones_amount ( from.mirror.strength, to.mirror.strength, &from.mirror.reach, &to.mirror.reach, 1, share );

	zones_amount ( from.spill.strength, to.spill.strength, &from.spill.reach, &to.spill.reach, 1, share );

	if ( later ) {

		from.tone = to.tone;
		from.dirt = to.dirt;
		from.bloom_shape = to.bloom_shape;
		from.eye.automatic = to.eye.automatic;
		from.focus.most = to.focus.most;
		from.focus.blades = to.focus.blades;
		from.focus.samples = to.focus.samples;
		from.motion.most = to.motion.most;
		from.motion.steps = to.motion.steps;
		from.mirror.thick = to.mirror.thick;
		from.mirror.rough = to.mirror.rough;
		from.mirror.rays = to.mirror.rays;
		from.spill.rays = to.spill.rays;
		from.mirror.rays_reach = to.mirror.rays_reach;
		from.mirror.rays_rough = to.mirror.rays_rough;

	}

}