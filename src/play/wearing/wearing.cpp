#include "play/wearing/wearing.h"
#include "play/characters/characters.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/shelf/shelf.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void play::wearing_tick ( world::world& in ) {

	stock::list < world::entity > dressed;

	if ( in.types.wear_3d < 0 || in.types.model_3d < 0 )
		return;

	characters_gather ( in, in.types.wear_3d, dressed );

	if ( dressed.empty ( ) )
		return;

	wearing_spare ( in );

	for ( world::entity one : dressed ) {

		const animation::shelf_model* model = characters_model ( in, one );
		lathe::wear_3d from;

		if ( !model || model->worn.choices.count ( ) != model->outfit.slots.count ( ) || !models::outfits_is ( model->path ) || !world::cells_read ( in, one, in.types.wear_3d, from ) )
			continue;

		models::outfit_worn worn = model->worn;

		if ( wearing_apply ( model->outfit, from, worn ) )
			characters_text_set ( in, one, in.types.model_3d, 0, models::outfits_path ( models::outfits_bare ( model->path ), model->outfit, worn ) );

	}

}

void play::wearing_spare ( world::world& in ) {

	stock::list < world::entity > drawn;
	stock::list < stock::text > worn;

	if ( animation::shelf_get ( ).models.count ( ) < SHELF_MODELS_FULL )
		return;

	characters_gather ( in, in.types.model_3d, drawn );

	for ( world::entity one : drawn ) {

		const uint8_t* cell = world::world_read ( in, one, in.types.model_3d );
		world::store_handle handle;

		if ( !cell )
			continue;

		stock::bytes_copy ( &handle, cell, 8 );

		stock::text path ( world::store_text ( in.data, handle ) );

		if ( models::outfits_is ( path ) && !worn.has ( path ) )
			worn.push ( stock::move ( path ) );

	}

	animation::shelf_spare ( worn );

}

bool play::wearing_apply ( const models::outfit& of, const lathe::wear_3d& from, models::outfit_worn& into ) {

	bool changed = false;

	for ( int32_t i = 0; i < of.slots.count ( ); i++ ) {

		int32_t at = from.find ( animation::machines_key ( of.slots [ i ].name.get ( ) ) );
		int32_t choice = into.choices [ i ];

		if ( at < 0 || !wearing_choice ( of.slots [ i ], from.values [ at ], choice ) || choice == into.choices [ i ] )
			continue;

		into.choices [ i ] = choice;
		changed = true;

	}

	for ( int32_t i = 0; i < of.shapes.count ( ); i++ ) {

		int32_t at = from.find ( animation::machines_key ( of.shapes [ i ].name.get ( ) ) );
		float value = at >= 0 ? __builtin_bit_cast ( float, from.values [ at ] ) : into.shapes [ i ];

		if ( !stock::is_finite ( value ) )
			continue;

		value = stock::clamp ( value, of.shapes [ i ].low, of.shapes [ i ].high );

		if ( stock::abs ( value - into.shapes [ i ] ) < OUTFIT_SHAPE_SAME )
			continue;

		into.shapes [ i ] = value;
		changed = true;

	}

	for ( int32_t i = 0; i < of.tints.count ( ); i++ ) {

		int32_t at = from.find ( animation::machines_key ( of.tints [ i ].name.get ( ) ) );

		if ( at < 0 || ( from.values [ at ] & 0xffffffu ) == into.tints [ i ] )
			continue;

		into.tints [ i ] = from.values [ at ] & 0xffffffu;
		changed = true;

	}

	return changed;

}

bool play::wearing_choice ( const models::outfit_slot& of, uint32_t value, int32_t& out ) {

	if ( value == 0 ) {

		out = -1;

		return true;

	}

	for ( int32_t i = 0; i < of.choices.count ( ); i++ ) {

		if ( animation::machines_key ( of.choices [ i ].name.get ( ) ) == value ) {

			out = i;

			return true;

		}

	}

	return false;

}