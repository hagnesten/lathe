#include "play/roving/roving.h"
#include "play/characters/characters.h"
#include "world/cells/cells.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/scalar/scalar.h"

void play::roving_tick ( world::world& in, float step ) {

	if ( in.types.rove_3d < 0 || in.types.animator_3d < 0 )
		return;

	stock::list < world::entity > roving;

	characters_gather ( in, in.types.rove_3d, roving );

	for ( world::entity one : roving ) {

		const animation::shelf_roving* kept = roving_of ( in, one );
		lathe::rove_3d* rove = world::cells_edit < lathe::rove_3d > ( in, one, in.types.rove_3d );
		animation::animator_input input;

		if ( !kept || kept->failed || !rove )
			continue;

		characters_input_read ( in, world::world_read ( in, one, in.types.animator_3d ), input );
		rove->waited += step;

		if ( !input.playing || !input.next.empty ( ) )
			continue;

		stock::vector3 wanted = { rove->wanted.x, rove->wanted.y, rove->wanted.z };
		animation::rove_ask ask = roving_ask ( in, one, *kept, input, wanted );

		ask.must = ask.now < 0 || roving_ending ( *kept, ask.now, input );

		if ( !ask.must && rove->waited < kept->made.every )
			continue;

		animation::rove_pick picked = animation::roving_search ( kept->made, kept->table, ask );

		rove->waited = 0.0f;
		rove->cost = picked.staying;

		if ( picked.frame < 0 )
			continue;

		rove->cost = picked.cost;
		roving_take ( *kept, picked, input );
		characters_input_write ( in, one, input );

	}

}

const animation::shelf_roving* play::roving_of ( const world::world& in, world::entity one ) {

	const animation::shelf_model* model = characters_model ( in, one );
	lathe::rove_3d rove;
	lathe::animator_3d animator;

	if ( !model || model->failed || !world::cells_read ( in, one, in.types.rove_3d, rove ) || !world::cells_read ( in, one, in.types.animator_3d, animator ) )
		return nullptr;

	const char* path = world::cells_text ( in, rove.rove );

	return path [ 0 ] && !world::cells_text ( in, animator.machine ) [ 0 ] ? animation::shelf_roving_find ( model, path ) : nullptr;

}

animation::rove_ask play::roving_ask ( const world::world& in, world::entity one, const animation::shelf_roving& kept, const animation::animator_input& input, stock::vector3 wanted ) {

	world::placed_transform placed = world::transforms_world ( in, one );
	animation::rove_ask made;

	made.now = animation::roving_frame ( kept.made, kept.table, animation::animators_plain_clip ( *kept.model, input ), input.time );

	if ( !stock::is_finite ( wanted.x ) || !stock::is_finite ( wanted.y ) || !stock::is_finite ( wanted.z ) )
		return made;

	made.wanted = stock::rotate ( stock::conjugate ( stock::normalize ( placed.rotation ) ), wanted );
	made.wanted.x = placed.scale.x != 0.0f ? made.wanted.x / placed.scale.x : 0.0f;
	made.wanted.z = placed.scale.z != 0.0f ? made.wanted.z / placed.scale.z : 0.0f;

	return made;

}

bool play::roving_ending ( const animation::shelf_roving& kept, int32_t frame, const animation::animator_input& input ) {

	const animation::rove_clip& one = kept.made.clips [ kept.table.frames [ frame ].from ];
	float left = kept.model->clips [ one.clip_at ].length - input.time;

	return !one.loop && left <= ( kept.made.fade + ROVING_MARGIN ) * stock::max ( input.speed, 1.0f );

}

void play::roving_take ( const animation::shelf_roving& kept, const animation::rove_pick& picked, animation::animator_input& input ) {

	const animation::rove_frame& frame = kept.table.frames [ picked.frame ];
	const stock::text& clip = kept.made.clips [ frame.from ].clip;

	input.loop = true;

	if ( input.clip.empty ( ) || kept.made.fade <= 0.0f ) {

		input.clip = clip;
		input.time = frame.time;

		return;

	}

	input.next = clip;
	input.next_time = frame.time;
	input.fade = kept.made.fade;
	input.faded = 0.0f;

}