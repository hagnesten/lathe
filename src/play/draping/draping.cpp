#include "play/draping/draping.h"
#include "animation/skeletal/shelf/shelf.h"
#include "animation/skeletal/hitboxes/hitboxes.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "play/bodies/bodies.h"
#include "play/characters/characters.h"
#include "play/drawing/drawing.h"
#include "play/enclosing/enclosing.h"
#include "play/moving/moving.h"
#include "play/taking/taking.h"
#include "physics/soft/squeezing/squeezing.h"
#include "world/cells/cells.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/schedule/schedule.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/bytes/bytes.h"

void play::draping_ready ( world::world& in, shared_space& of, float step, int64_t tick, stock::list < drape >& before, drape_tick& out ) {

	stock::list < world::entity > found;
	stock::list < drape_pin > pins;
	int32_t next = 0;

	draping_gather ( in, found );
	out.any = !found.empty ( ) || !before.empty ( );

	if ( !out.any )
		return;

	draping_pins ( in, pins );

	for ( world::entity one : found ) {

		drape_soft what;
		forming_cloth cloth;
		uint64_t key = bodies_key ( one );
		world::entity within = enclosing_of ( in, one );
		physics::far_pose place = draping_place ( in, within, one );
		const physics::pose& at = place.at;

		draping_look_up ( in, one, what );

		while ( next < before.count ( ) && before [ next ].head.key < key )
			next++;

		if ( !forming_find_cloth ( what.model, what.want, cloth ) )
			continue;

		bool hair = what.want.kind == soft_kind::HAIR;
		bool body = what.want.kind != soft_kind::CLOTH && !hair;
		drape& made = out.now.emplace ( );
		drape_work& job = out.work.emplace ( );

		if ( next < before.count ( ) && draping_same ( key, before [ next ], cloth ) )
			made = stock::move ( before [ next++ ] );
		else
			physics::softness_start ( *cloth.form.get ( ), at, place.block, made.state );

		made.head.position = made.head.position + ( made.block - place.block );
		made.block = place.block;

		job.form = cloth.form;
		job.one = one;
		job.taken = taking_soft ( in, one, cloth.form.get ( )->rest.count ( ), step, made.state, made.rips );

		if ( job.taken ) {

			made.head.key = key;
			made.head.shape = cloth.shape;
			made.head.position = at.position;
			made.head.rotation = at.rotation;

			continue;

		}

		if ( made.head.key && draping_moved ( { made.head.position, made.head.rotation }, at, body && !cloth.form.get ( )->anchored, step ) )
			draping_carry ( place, made );

		job.strength = draping_told ( in, one ) ? 0.0f : what.strength;
		job.rule = what.rule;
		job.rule.from = made.head.key ? physics::pose { made.head.position, made.head.rotation } : at;
		job.rule.to = at;
		job.rule.block = place.block;

		if ( hair && what.rule.collide )
			draping_guards ( in, within, one, place, what.want.hair.length, job.rule.guards );

		job.rule.frame = enclosing_find ( of, within );
		job.rule.time = static_cast < double > ( tick ) * static_cast < double > ( step );
		draping_hold ( cloth, what, place, one, pins, made, job.pins );

		if ( !made.head.key && !body && !hair )
			physics::softness_ruffle ( *cloth.form.get ( ), made.state );

		if ( !made.head.key && hair )
			draping_settle ( of.space, *cloth.form.get ( ), job.rule, job.pins, made.state );

		job.mark = what.mark;
		made.head.key = key;
		made.head.shape = cloth.shape;
		made.head.position = at.position;
		made.head.rotation = at.rotation;

	}

}

void play::draping_items ( drape_tick& from, float step, stock::list < mix_item >& out ) {

	for ( int32_t i = 0; i < from.work.count ( ); i++ )
		if ( !from.work [ i ].taken )
			mixing_add ( { from.work [ i ].form.get ( ), &from.work [ i ].rule, &from.work [ i ].pins, &from.now [ i ].state, &from.work [ i ].run }, from.now [ i ].head.key, from.work [ i ].mark, from.now [ i ].head.set, step, out );

}

bool play::draping_told ( const world::world& in, world::entity one ) {

	lathe::network told;

	return in.types.net_soft >= 0 && in.types.network >= 0 && world::world_has ( in, one, in.types.net_soft ) && world::world_has ( in, one, in.types.net_entity ) && world::cells_resource ( in, in.types.network, told ) && told.role == lathe::NETWORK_CLIENT;

}

void play::draping_end ( world::world& in, shared_space& of, float step, jobs::pool* workers, drape_tick& from ) {

	stock::list < drape >& now = from.now;
	stock::list < drape_work >& work = from.work;
	jobs::gang gang;

	if ( !from.any )
		return;

	jobs::gang_add ( gang, work.count ( ), 1 );
	jobs::gang_run ( gang, workers, [ & ] ( int32_t, int32_t i, int32_t ) {

		if ( !work [ i ].taken && work [ i ].strength > 0.0f && physics::tearing_run ( *work [ i ].form.get ( ), work [ i ].strength, now [ i ].state, now [ i ].rips ) )
			now [ i ].state.quiet = 0.0f;

		if ( !work [ i ].taken && work [ i ].form.get ( )->hair.points > 0 )
			draping_ride ( work [ i ].rule, now [ i ].state );

		if ( !work [ i ].form.get ( )->cells.empty ( ) )
			work [ i ].fit = physics::squeezing_fit ( *work [ i ].form.get ( ), now [ i ].state, now [ i ].head.rotation );

	} );

	for ( int32_t i = 0; i < work.count ( ); i++ ) {

		if ( !work [ i ].taken )
			physics::softness_finish ( of.space, work [ i ].run, step );

		if ( work [ i ].form.get ( )->cells.empty ( ) || ( work [ i ].form.get ( )->anchored && !work [ i ].taken ) || ( !work [ i ].taken && work [ i ].run.points.empty ( ) ) )
			continue;

		now [ i ].block = work [ i ].fit.block;
		now [ i ].head.position = work [ i ].fit.at.position;
		now [ i ].head.rotation = work [ i ].fit.at.rotation;
		draping_follow ( in, work [ i ].one, work [ i ].fit );

	}

	draping_save ( in, now );

}

void play::draping_settle ( const physics::space& in, const physics::soft_form& form, physics::soft_rule rule, const stock::list < physics::soft_pin >& pins, physics::soft_state& of ) {

	rule.rate = DRAPING_SETTLE_RATE;
	rule.damping = stock::max ( rule.damping, DRAPING_SETTLE_DAMPING );

	for ( int32_t i = 0; i < DRAPING_SETTLE_STEPS; i++ ) {

		physics::soft_run run;

		physics::softness_solve ( in, form, rule, { }, pins, of, DRAPING_SETTLE_STEP, run );

	}

	for ( stock::vector3& velocity : of.velocities )
		velocity = { };

	of.before = of.points;
	of.quiet = 0.0f;

}

void play::draping_gather ( const world::world& in, stock::list < world::entity >& out ) {

	stock::list < world::entity > bodies;
	stock::list < world::entity > hairs;

	moving_gather ( in, in.types.cloth_3d, out );
	moving_gather ( in, in.types.soft_body_3d, bodies );
	moving_gather ( in, in.types.hair_3d, hairs );

	for ( world::entity one : bodies )
		if ( !world::world_has ( in, one, in.types.cloth_3d ) )
			out.push ( one );

	for ( world::entity one : hairs )
		if ( !world::world_has ( in, one, in.types.cloth_3d ) && !world::world_has ( in, one, in.types.soft_body_3d ) )
			out.push ( one );

	if ( !bodies.empty ( ) || !hairs.empty ( ) )
		stock::sort_stable ( out, [ ] ( world::entity a, world::entity b ) {

			return bodies_key ( a ) < bodies_key ( b );

		} );

}

bool play::draping_soft ( const world::world& in, world::entity one ) {

	return world::world_has ( in, one, in.types.cloth_3d ) || world::world_has ( in, one, in.types.soft_body_3d ) || world::world_has ( in, one, in.types.hair_3d );

}

bool play::draping_same ( uint64_t key, const drape& of, forming_cloth& cloth ) {

	if ( of.head.key != key || of.head.shape != cloth.shape || of.head.count != cloth.form.get ( )->rest.count ( ) + of.head.splits )
		return false;

	return of.head.splits == 0 || forming_tear_cloth ( of.rips, cloth );

}

void play::draping_look_up ( const world::world& in, world::entity one, drape_soft& out ) {

	out = drape_soft ( );

	if ( world::world_has ( in, one, in.types.cloth_3d ) ) {

		lathe::cloth_3d what;

		stock::bytes_copy ( &what, world::world_read ( in, one, in.types.cloth_3d ), sizeof ( what ) );
		draping_cloth ( in, what, out );

	} else if ( world::world_has ( in, one, in.types.soft_body_3d ) ) {

		lathe::soft_body_3d what;

		stock::bytes_copy ( &what, world::world_read ( in, one, in.types.soft_body_3d ), sizeof ( what ) );
		draping_body ( in, what, out );

	} else {

		lathe::hair_3d what;

		world::cells_read ( in, one, in.types.hair_3d, what );
		draping_hair ( in, what, out );

	}

	out.want.size = stock::max ( out.want.size, stock::vector3 { DRAPING_SMALLEST, DRAPING_SMALLEST, DRAPING_SMALLEST } );
	out.want.scale = drawing_place ( in, one ).scale;
	out.rule.rate = stock::clamp ( out.rule.rate, DRAPING_RATE_LEAST, DRAPING_RATE_MOST );
	out.rule.layer = stock::min ( out.rule.layer, static_cast < uint32_t > ( SHAPES_LAYERS - 1 ) );

}

void play::draping_cloth ( const world::world& in, const lathe::cloth_3d& from, drape_soft& out ) {

	out.want.size = { from.size.x, from.size.y, 0.0f };
	out.want.columns = stock::clamp ( from.columns, 1, DRAPING_CELLS_MOST );
	out.want.rows = stock::clamp ( from.rows, 1, DRAPING_CELLS_MOST );
	out.want.how.weight = stock::max ( from.weight, DRAPING_LIGHTEST );
	out.want.how.stretch = from.stretch;
	out.want.how.shear = from.shear;
	out.want.how.bend = from.bend * 0.001f;
	out.model = world::cells_text ( in, from.model );
	out.picture = world::cells_text ( in, from.picture );
	out.color = { from.color.x, from.color.y, from.color.z, from.color.w };
	out.metal = from.metal;
	out.rough = from.rough;
	out.want.steps = stock::text ( world::cells_text ( in, from.steps ) );
	out.strength = from.strength;
	out.hold = from.hold;
	out.rule.damping = stock::max ( from.damping, 0.0f );
	out.rule.air = stock::max ( from.air, 0.0f );
	out.rule.thickness = stock::max ( from.thickness, DRAPING_SMALLEST );
	out.rule.friction = stock::max ( from.friction, 0.0f );
	out.rule.rate = from.rate;
	out.rule.layer = from.layer;
	out.rule.collide = from.collide;
	out.rule.folds = from.folds;
	out.mark = stock::hash_bytes ( &from, __builtin_offsetof ( lathe::cloth_3d, steps ) );

}

void play::draping_body ( const world::world& in, const lathe::soft_body_3d& from, drape_soft& out ) {

	out.want.kind = from.shape == lathe::SOFT_MODEL ? soft_kind::MODEL : from.shape == lathe::SOFT_BOX ? soft_kind::BOX : soft_kind::BALL;
	out.want.size = { from.size.x, from.size.y, from.size.z };
	out.want.steps = stock::text ( world::cells_text ( in, from.steps ) );
	out.want.inside.mass = stock::max ( from.mass, DRAPING_LIGHTEST );
	out.want.inside.stiffness = from.stiffness * 1000.0f;
	out.want.inside.bulge = from.bulge;
	out.want.inside.cells = stock::clamp ( from.cells, 1, FILLING_CELLS_MOST );
	out.model = from.shape == lathe::SOFT_MODEL ? world::cells_text ( in, from.model ) : "";
	out.picture = world::cells_text ( in, from.picture );
	out.color = { from.color.x, from.color.y, from.color.z, from.color.w };
	out.metal = from.metal;
	out.rough = from.rough;
	out.rule.damping = stock::max ( from.damping, 0.0f );
	out.rule.air = stock::max ( from.air, 0.0f );
	out.rule.thickness = DRAPING_SKIN;
	out.rule.friction = stock::max ( from.friction, 0.0f );
	out.rule.rate = from.rate;
	out.rule.layer = from.layer;
	out.rule.collide = from.collide;
	out.mark = stock::hash_bytes ( &from, __builtin_offsetof ( lathe::soft_body_3d, steps ) );

}

void play::draping_hair ( const world::world& in, const lathe::hair_3d& from, drape_soft& out ) {

	physics::hair_rule& hair = out.want.hair;

	out.want.kind = soft_kind::HAIR;
	out.want.size = { from.size.x, from.size.y, from.size.z };
	hair.strands = stock::clamp ( from.strands, 3, GROWING_STRANDS_MOST );
	hair.locks = stock::clamp ( from.locks, 1, GROWING_LOCKS_MOST );
	hair.points = stock::clamp ( from.points, GROWING_POINTS_LEAST, GROWING_POINTS_MOST );
	hair.seed = from.seed;
	hair.cover = stock::clamp ( from.cover, 0.0f, 1.0f );
	hair.length = stock::max ( from.length, DRAPING_SMALLEST );
	hair.uneven = stock::clamp ( from.uneven, 0.0f, 1.0f );
	hair.lie = stock::clamp ( from.lie, 0.0f, 1.0f );
	hair.comb = { from.comb.x, from.comb.y, from.comb.z };
	hair.weight = stock::max ( from.weight, DRAPING_SMALLEST ) * 0.001f;
	hair.bend = stock::max ( from.bend, 0.0f ) * 0.000001f;
	hair.hold = stock::max ( from.hold, 0.0f );
	hair.width = stock::max ( from.width, 0.0f );
	out.model = world::cells_text ( in, from.model );
	out.picture = world::cells_text ( in, from.picture );
	out.material = world::cells_text ( in, from.material );
	out.color = { from.color.x, from.color.y, from.color.z, from.color.w };
	out.rough = from.rough;
	out.rule.damping = stock::max ( from.damping, 0.0f );
	out.rule.air = stock::max ( from.air, 0.0f );
	out.rule.thickness = stock::max ( from.thickness, DRAPING_SMALLEST );
	out.rule.friction = stock::max ( from.friction, 0.0f );
	out.rule.rate = from.rate;
	out.rule.layer = from.layer;
	out.rule.collide = from.collide;

	uint8_t grown [ sizeof ( from ) - sizeof ( from.material ) ];

	stock::bytes_copy ( grown, &from, __builtin_offsetof ( lathe::hair_3d, material ) );
	stock::bytes_copy ( grown + __builtin_offsetof ( lathe::hair_3d, material ), &from.color, sizeof ( grown ) - __builtin_offsetof ( lathe::hair_3d, material ) );
	out.mark = stock::hash_bytes ( grown, sizeof ( grown ) );

}

world::entity play::draping_character ( const world::world& in, world::entity one, int32_t& joint ) {

	lathe::hair_3d what;
	world::entity above = one;

	joint = -1;

	if ( !world::cells_read ( in, one, in.types.hair_3d, what ) || !world::cells_text ( in, what.joint ) [ 0 ] )
		return world::entity ( );

	while ( above.valid ( ) && !world::world_has ( in, above, in.types.skeleton_3d ) )
		above = world::hierarchy_parent ( in, above );

	const animation::shelf_model* model = above.valid ( ) ? characters_model ( in, above ) : nullptr;

	if ( model && !model->failed )
		joint = animation::skeletons_find ( model->bones, world::cells_text ( in, what.joint ) );

	return joint < 0 ? world::entity ( ) : above;

}

bool play::draping_joint ( const world::world& in, world::entity within, world::entity one, world::placed_transform& out ) {

	int32_t joint = -1;
	world::entity above = draping_character ( in, one, joint );
	animation::pose posed;
	stock::list < stock::transform > places;
	world::placed_transform held;

	if ( !above.valid ( ) )
		return false;

	const animation::skeleton& bones = characters_model ( in, above )->bones;

	if ( !characters_pose_shown ( in, above, posed ) )
		animation::skeletons_rest ( bones, posed );

	animation::skeletons_places ( bones, posed, places );
	held.position = stock::precise ( places [ joint ].position );
	held.rotation = places [ joint ].rotation;
	held.scale = places [ joint ].scale;
	out = world::transforms_combine ( world::transforms_combine ( enclosing_seen ( in, within, above ), held ), world::transforms_local ( in, one ) );

	return true;

}

void play::draping_guards ( const world::world& in, world::entity within, world::entity one, const physics::far_pose& head, float reach, stock::list < physics::soft_guard >& out ) {

	int32_t joint = -1;
	world::entity above = draping_character ( in, one, joint );
	stock::list < animation::bone_capsule > bones;
	stock::list < animation::hit_capsule > capsules;
	animation::pose posed;

	if ( !above.valid ( ) )
		return;

	const animation::shelf_model& model = *characters_model ( in, above );
	world::placed_transform placed = enclosing_seen ( in, within, above );
	stock::transform body;

	body.position = stock::relative ( placed.position, stock::precise ( head.block ) );
	body.rotation = stock::normalize ( placed.rotation );
	body.scale = placed.scale;
	characters_pose_read ( in, above, model.bones, posed );
	animation::hitboxes_bones ( model, bones );
	animation::hitboxes_place ( model, bones, posed, body, capsules );

	for ( const animation::hit_capsule& bone : capsules ) {

		physics::soft_guard made = { physics::pose_point_back ( head.at, bone.a ), physics::pose_point_back ( head.at, bone.b ), bone.radius };
		stock::vector3 along = made.b - made.a;
		float part = stock::clamp ( -stock::dot ( made.a, along ) / stock::max ( stock::length_squared ( along ), DRAPING_SMALLEST * DRAPING_SMALLEST ), 0.0f, 1.0f );

		if ( bone.joint != joint && stock::length ( made.a + along * part ) < reach * 2.0f + made.radius )
			out.push ( made );

	}

}

void play::draping_ride ( const physics::soft_rule& rule, physics::soft_state& of ) {

	physics::pose back = physics::pose_shifted ( rule.from, rule.block - of.from );
	physics::pose into = physics::pose_shifted ( rule.to, rule.block - of.from );

	for ( stock::vector3& point : of.before )
		point = physics::pose_point ( into, physics::pose_point_back ( back, point ) );

}

physics::far_pose play::draping_place ( const world::world& in, world::entity within, world::entity one ) {

	world::placed_transform placed;
	physics::far_pose made;

	if ( !draping_joint ( in, within, one, placed ) )
		placed = enclosing_seen ( in, within, one );

	made.at = { physics::frames_split ( placed.position, made.block ), stock::normalize ( placed.rotation ) };

	return made;

}

void play::draping_pins ( const world::world& in, stock::list < drape_pin >& out ) {

	stock::list < world::entity > found;

	moving_gather ( in, in.types.soft_pin_3d, found );

	for ( world::entity one : found ) {

		lathe::soft_pin_3d what;
		drape_pin made;

		stock::bytes_copy ( &what, world::world_read ( in, one, in.types.soft_pin_3d ), sizeof ( what ) );
		stock::bytes_copy ( &made.cloth, &what.held, 8 );

		if ( !made.cloth.valid ( ) )
			for ( made.cloth = one; made.cloth.valid ( ) && !draping_soft ( in, made.cloth ); )
				made.cloth = world::hierarchy_parent ( in, made.cloth );

		made.key = bodies_key ( one );
		made.place = draping_place ( in, enclosing_of ( in, made.cloth ), one );
		made.radius = what.radius;
		out.push ( made );

	}

}

int32_t play::draping_edges ( const drape_soft& what, const forming_cloth& cloth ) {

	return cloth.model || what.want.kind != soft_kind::CLOTH ? 0 : ( what.want.columns + 1 ) * ( what.want.rows + 1 );

}

bool play::draping_edge ( const drape_soft& what, int32_t point ) {

	int32_t row = point / ( what.want.columns + 1 );
	int32_t column = point % ( what.want.columns + 1 );
	bool side = column == 0 || column == what.want.columns;

	if ( what.hold == lathe::CLOTH_TOP )
		return row == 0;

	if ( what.hold == lathe::CLOTH_CORNERS )
		return row == 0 && side;

	if ( what.hold == lathe::CLOTH_SIDE )
		return column == 0;

	return what.hold == lathe::CLOTH_ROUND && ( side || row == 0 || row == what.want.rows );

}

bool play::draping_held ( const drape_soft& what, const forming_cloth& cloth, int32_t point ) {

	const stock::list < physics::soft_treat >& treats = cloth.form.get ( )->treats;
	physics::soft_held held = point < treats.count ( ) ? treats [ point ].held : physics::soft_held::AS_SET;

	if ( held != physics::soft_held::AS_SET )
		return held == physics::soft_held::HELD;

	return point < draping_edges ( what, cloth ) && draping_edge ( what, point );

}

void play::draping_hold ( const forming_cloth& cloth, const drape_soft& what, const physics::far_pose& at, world::entity one, const stock::list < drape_pin >& pins, drape& of, stock::list < physics::soft_pin >& out ) {

	const stock::list < stock::vector3 >& rest = cloth.form.get ( )->rest;
	stock::list < uint8_t > taken;
	stock::list < drape_hold > kept;
	physics::pose near = physics::far_near ( at, of.state.from );

	taken.resize ( rest.count ( ) );

	for ( const drape_pin& pin : pins ) {

		int32_t first = kept.count ( );
		physics::pose held = physics::far_near ( pin.place, of.state.from );

		if ( pin.cloth != one )
			continue;

		for ( const drape_hold& hold : of.holds )
			if ( hold.pin == pin.key )
				kept.push ( hold );

		if ( kept.count ( ) == first ) {

			int32_t old = of.holds.count ( );

			draping_catch ( pin, of );
			kept.add ( of.holds.data ( ) + old, of.holds.count ( ) - old );

		}

		for ( int32_t i = first; i < kept.count ( ); i++ ) {

			if ( !taken [ kept [ i ].point ] )
				out.push ( { kept [ i ].point, of.state.from, physics::pose_point ( held, kept [ i ].at ) } );

			taken [ kept [ i ].point ] = 1;

		}

	}

	of.holds = stock::move ( kept );

	for ( int32_t i = 0; i < cloth.form.get ( )->hair.holds.count ( ); i++ )
		if ( !taken [ i ] && i % cloth.form.get ( )->hair.points < 2 )
			out.push ( { i, of.state.from, physics::pose_point ( near, rest [ i ] ) } );

	for ( int32_t i = 0; i < rest.count ( ) && what.want.kind != soft_kind::HAIR; i++ )
		if ( !taken [ i ] && draping_held ( what, cloth, i ) )
			out.push ( { i, of.state.from, physics::pose_point ( near, rest [ i ] ) } );

}

void play::draping_catch ( const drape_pin& pin, drape& of ) {

	const stock::list < stock::vector3 >& points = of.state.points;
	physics::pose at = physics::far_near ( pin.place, of.state.from );
	int32_t nearest = 0;
	float least = stock::length ( points [ 0 ] - at.position );

	for ( int32_t i = 0; i < points.count ( ); i++ ) {

		float apart = stock::length ( points [ i ] - at.position );

		if ( apart < least ) {

			least = apart;
			nearest = i;

		}

		if ( apart <= pin.radius )
			of.holds.push ( { pin.key, i, physics::pose_point_back ( at, points [ i ] ) } );

	}

	if ( least > pin.radius )
		of.holds.push ( { pin.key, nearest, physics::pose_point_back ( at, points [ nearest ] ) } );

}

bool play::draping_moved ( const physics::pose& from, const physics::pose& to, bool body, float step ) {

	if ( stock::length ( to.position - from.position ) > ( body ? DRAPING_NUDGE : DRAPING_JUMP * step ) )
		return true;

	return body && stock::abs ( stock::dot ( from.rotation, to.rotation ) ) < DRAPING_TURNED;

}

void play::draping_carry ( const physics::far_pose& to, drape& of ) {

	physics::pose from = { of.head.position - ( of.state.from - of.block ), of.head.rotation };
	physics::pose into = to.at;

	of.state.quiet = 0.0f;
	of.state.from = physics::softness_origin ( into.position ) + to.block;
	into = physics::far_near ( to, of.state.from );

	for ( stock::vector3& point : of.state.points )
		point = physics::pose_point ( into, physics::pose_point_back ( from, point ) );

	for ( stock::vector3& velocity : of.state.velocities )
		velocity = physics::pose_vector ( to.at, physics::pose_vector_back ( from, velocity ) );

}

void play::draping_follow ( world::world& in, world::entity one, const physics::far_pose& to ) {

	world::entity above = world::hierarchy_parent ( in, one );
	stock::vector3d position = physics::frames_whole ( to.at.position, to.block );
	stock::quaternion rotation = to.at.rotation;

	if ( above.valid ( ) )
		bodies_into_parent ( in, above, position, rotation );

	bodies_put_place ( in, one, position, rotation );

}

void play::draping_read ( const world::world& in, stock::list < drape >& out ) {

	static_assert ( sizeof ( drape_head ) == DRAPING_HEAD_BYTES && sizeof ( drape_hold ) == DRAPING_HOLD_BYTES, "a saved cloth has no padding" );

	int32_t size = 0;
	int32_t at = 0;
	const uint8_t* bytes = bodies_saved ( in, BODIES_CLOTHS, size );

	auto take = [ & ] ( auto& into, int32_t count ) {

		int32_t wide = static_cast < int32_t > ( sizeof ( into [ 0 ] ) );

		if ( count < 0 || count > ( size - at ) / wide )
			return false;

		into.resize ( count );
		stock::bytes_copy ( into.data ( ), bytes + at, count * wide );
		at += count * wide;

		return true;

	};

	out.clear ( );

	while ( at + DRAPING_HEAD_BYTES <= size ) {

		drape& made = out.emplace ( );

		stock::bytes_copy ( &made.head, bytes + at, DRAPING_HEAD_BYTES );
		at += DRAPING_HEAD_BYTES;

		if ( !take ( made.holds, made.head.holds ) || !take ( made.rips.splits, made.head.splits ) || !take ( made.rips.tears, made.head.tears ) || !take ( made.state.points, made.head.count ) || !take ( made.state.before, made.head.count ) || !take ( made.state.velocities, made.head.count ) ) {

			out.pop ( );

			return;

		}

		made.state.quiet = made.head.quiet;
		made.state.from = made.head.from;
		made.block = physics::frames_block ( stock::precise ( made.head.from ) );

	}

}

void play::draping_save ( world::world& in, const stock::list < drape >& from ) {

	stock::list < uint8_t > bytes;

	auto put = [ & ] ( const auto& list ) {

		bytes.add ( reinterpret_cast < const uint8_t* > ( list.data ( ) ), list.count ( ) * static_cast < int32_t > ( sizeof ( list [ 0 ] ) ) );

	};

	for ( const drape& one : from ) {

		drape_head head = one.head;

		head.count = one.state.points.count ( );
		head.holds = one.holds.count ( );
		head.splits = one.rips.splits.count ( );
		head.tears = one.rips.tears.count ( );
		head.quiet = one.state.quiet;
		head.from = one.state.from;
		head.position = head.position + ( one.block - physics::frames_block ( stock::precise ( head.from ) ) );
		bytes.add ( reinterpret_cast < const uint8_t* > ( &head ), DRAPING_HEAD_BYTES );
		put ( one.holds );
		put ( one.rips.splits );
		put ( one.rips.tears );
		put ( one.state.points );
		put ( one.state.before );
		put ( one.state.velocities );

	}

	bodies_save ( in, BODIES_CLOTHS, bytes );

}

int32_t play::draping_bytes ( const drape_head& head ) {

	return DRAPING_HEAD_BYTES + head.holds * DRAPING_HOLD_BYTES + head.splits * static_cast < int32_t > ( sizeof ( int32_t ) ) + head.tears * static_cast < int32_t > ( sizeof ( physics::soft_tear ) ) + head.count * 3 * static_cast < int32_t > ( sizeof ( stock::vector3 ) );

}

bool play::draping_find ( const world::world& in, uint64_t key, int32_t& at, drape_head& head ) {

	int32_t size = 0;
	const uint8_t* bytes = bodies_saved ( in, BODIES_CLOTHS, size );

	at = 0;

	while ( at + DRAPING_HEAD_BYTES <= size ) {

		stock::bytes_copy ( &head, bytes + at, DRAPING_HEAD_BYTES );

		int32_t wide = draping_bytes ( head );

		if ( head.key >= key || wide < DRAPING_HEAD_BYTES || wide > size - at )
			return head.key == key && wide >= DRAPING_HEAD_BYTES && wide <= size - at;

		at += wide;

	}

	return false;

}

bool play::draping_lift ( const world::world& in, world::entity one, stock::list < uint8_t >& out ) {

	drape_head head;
	int32_t size = 0;
	int32_t at = 0;

	out.clear ( );

	if ( !draping_find ( in, bodies_key ( one ), at, head ) )
		return false;

	out.add ( bodies_saved ( in, BODIES_CLOTHS, size ) + at, draping_bytes ( head ) );

	return true;

}

void play::draping_lay ( world::world& in, const stock::list < uint8_t >& from ) {

	stock::list < uint8_t > made;
	drape_head laid;
	drape_head head;
	int32_t size = 0;
	int32_t at = 0;

	if ( from.count ( ) < DRAPING_HEAD_BYTES )
		return;

	stock::bytes_copy ( &laid, from.data ( ), DRAPING_HEAD_BYTES );

	bool found = draping_find ( in, laid.key, at, head );
	const uint8_t* bytes = bodies_saved ( in, BODIES_CLOTHS, size );
	int32_t after = found ? at + draping_bytes ( head ) : at;

	made.add ( bytes, at );
	made.add ( from.data ( ), from.count ( ) );
	made.add ( bytes + after, size - after );
	bodies_save ( in, BODIES_CLOTHS, made );

}

stock::vector3 play::draping_speed ( const stock::list < uint8_t >& of ) {

	stock::vector3 sum;
	drape_head head;

	if ( of.count ( ) < DRAPING_HEAD_BYTES )
		return sum;

	stock::bytes_copy ( &head, of.data ( ), DRAPING_HEAD_BYTES );

	const uint8_t* from = of.data ( ) + of.count ( ) - head.count * static_cast < int32_t > ( sizeof ( stock::vector3 ) );

	for ( int32_t i = 0; i < head.count; i++ ) {

		stock::vector3 one;

		stock::bytes_copy ( &one, from + i * static_cast < int32_t > ( sizeof ( one ) ), sizeof ( one ) );
		sum = sum + one;

	}

	return head.count > 0 ? sum * ( 1.0f / static_cast < float > ( head.count ) ) : sum;

}

void play::draping_hasten ( stock::list < uint8_t >& of, stock::vector3 to ) {

	stock::vector3 more = to - draping_speed ( of );
	drape_head head;

	if ( of.count ( ) < DRAPING_HEAD_BYTES || stock::length_squared ( more ) == 0.0f )
		return;

	stock::bytes_copy ( &head, of.data ( ), DRAPING_HEAD_BYTES );
	head.quiet = 0.0f;
	stock::bytes_copy ( of.data ( ), &head, DRAPING_HEAD_BYTES );

	uint8_t* into = of.data ( ) + of.count ( ) - head.count * static_cast < int32_t > ( sizeof ( stock::vector3 ) );

	for ( int32_t i = 0; i < head.count; i++ ) {

		stock::vector3 one;
		uint8_t* cell = into + i * static_cast < int32_t > ( sizeof ( one ) );

		stock::bytes_copy ( &one, cell, sizeof ( one ) );
		one = one + more;
		stock::bytes_copy ( cell, &one, sizeof ( one ) );

	}

}

bool play::draping_shown ( const world::world& in, world::entity one, const stock::list < drape >& all, forming_cloth& cloth, stock::list < stock::vector3 >& points, stock::vector3& block ) {

	drape_soft what;
	uint64_t key = bodies_key ( one );
	float blend = in.smooth ? in.smooth->blend : 1.0f;

	draping_look_up ( in, one, what );
	points.clear ( );

	if ( !forming_find_cloth ( what.model, what.want, cloth ) )
		return false;

	int32_t at = stock::count_below ( all, [ & ] ( const drape& kept ) {

		return kept.head.key < key;

	} );

	physics::far_pose place = draping_place ( in, enclosing_of ( in, one ), one );

	block = place.block;

	if ( at < all.count ( ) && draping_same ( key, all [ at ], cloth ) ) {

		physics::pose held = { all [ at ].head.position - ( all [ at ].state.from - all [ at ].block ), all [ at ].head.rotation };
		stock::vector3 from = all [ at ].state.from - block;

		for ( int32_t i = 0; i < all [ at ].head.count; i++ )
			points.push ( stock::lerp ( all [ at ].state.before [ i ], all [ at ].state.points [ i ], blend ) + from );

		for ( int32_t i = 0; i < points.count ( ) && what.want.kind == soft_kind::HAIR; i++ )
			points [ i ] = physics::pose_point ( place.at, physics::pose_point_back ( held, points [ i ] - from ) );

		return true;

	}

	for ( stock::vector3 point : cloth.form.get ( )->rest )
		points.push ( physics::pose_point ( place.at, point ) );

	return true;

}