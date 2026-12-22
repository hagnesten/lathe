#include "play/morphs/morphs.h"
#include "play/characters/characters.h"
#include "animation/skeletal/sampling/sampling.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"

void play::morphs_apply ( const lathe::morph_3d& from, const animation::skeleton& bones, stock::list < float >& weights ) {

	float amount = stock::clamp ( from.amount, 0.0f, 1.0f );

	if ( weights.count ( ) != bones.morphs.count ( ) )
		return;

	for ( int32_t i = 0; i < weights.count ( ); i++ ) {

		int32_t at = from.find ( bones.morphs [ i ].key );

		if ( at >= 0 )
			weights [ i ] += ( from.values [ at ] - weights [ i ] ) * amount;

	}

}

void play::morphs_playing ( const animation::shelf_model& model, const graphics::mesh_item& item, stock::list < float >& out ) {

	animation::pose posed = model.rest;

	for ( int32_t i = 0; item.animated && i < model.clips.count ( ); i++ ) {

		const models::model_clip& clip = model.clips [ i ];

		if ( !item.clip.empty ( ) && !( clip.name == item.clip ) )
			continue;

		animation::sampling_clip ( model.bones, clip, animation::sampling_time ( item.clip_time, clip.length, item.loop ), posed );

		break;

	}

	out = stock::move ( posed.weights );

}

void play::morphs_drawn ( const world::world& in, world::entity one, graphics::mesh_item& item ) {

	lathe::morph_3d kept;

	if ( !world::cells_read ( in, one, in.types.morph_3d, kept ) )
		return;

	const animation::shelf_model* model = characters_model ( in, one );

	if ( !model || model->failed || model->bones.morphs.empty ( ) )
		return;

	if ( item.weights.count ( ) != model->bones.morphs.count ( ) )
		morphs_playing ( *model, item, item.weights );

	morphs_apply ( kept, model->bones, item.weights );

}