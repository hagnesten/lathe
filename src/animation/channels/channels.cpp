#include "animation/channels/channels.h"
#include "animation/affine/affine.h"
#include "world/store/store.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/text/text.h"

const char* animation::channels_name ( uint32_t channel ) {

	const char* names [ CHANNELS_COUNT ] = { "x", "y", "angle", "scale_x", "scale_y", "picture", "alpha", "frame", "event" };

	return channel < CHANNELS_COUNT ? names [ channel ] : "";

}

bool animation::channels_find ( const char* name, uint32_t& out ) {

	for ( uint32_t i = 0; i < CHANNELS_COUNT; i++ ) {

		if ( !stock::equal ( name, channels_name ( i ) ) )
			continue;

		out = i;

		return true;

	}

	return false;

}

bool animation::channels_stepped ( uint32_t channel ) {

	return channel == CHANNELS_PICTURE || channel == CHANNELS_FRAME || channel == CHANNELS_EVENT;

}

bool animation::channels_get ( const world::world& in, world::entity one, uint32_t channel, float& out ) {

	const uint8_t* cell = nullptr;

	switch ( channel ) {

		case CHANNELS_X:
		case CHANNELS_Y: {

			double value [ 2 ] = { 0.0, 0.0 };

			if ( ( cell = world::world_read ( in, one, in.types.position ) ) || ( cell = world::world_read ( in, one, in.types.position_2d ) ) )
				stock::bytes_copy ( value, cell, 16 );

			out = static_cast < float > ( value [ channel == CHANNELS_X ? 0 : 1 ] );

			return true;

		}

		case CHANNELS_ANGLE: {

			out = 0.0f;

			if ( ( cell = world::world_read ( in, one, in.types.rotation_2d ) ) ) {

				stock::bytes_copy ( &out, cell, 4 );

			} else if ( ( cell = world::world_read ( in, one, in.types.rotation ) ) ) {

				stock::quaternion turn;

				stock::bytes_copy ( &turn, cell, 16 );
				out = affine_turn ( turn );

			}

			return true;

		}

		case CHANNELS_SCALE_X:
		case CHANNELS_SCALE_Y: {

			float value [ 2 ] = { 1.0f, 1.0f };

			if ( ( cell = world::world_read ( in, one, in.types.scale ) ) || ( cell = world::world_read ( in, one, in.types.scale_2d ) ) )
				stock::bytes_copy ( value, cell, 8 );

			out = value [ channel == CHANNELS_SCALE_X ? 0 : 1 ];

			return true;

		}

		case CHANNELS_ALPHA:

			if ( !( cell = world::world_read ( in, one, in.types.sprite_2d ) ) )
				return false;

			stock::bytes_copy ( &out, cell + 20, 4 );

			return true;

		case CHANNELS_FRAME: {

			uint32_t frame = 0;

			if ( !( cell = world::world_read ( in, one, in.types.sprite_2d ) ) )
				return false;

			stock::bytes_copy ( &frame, cell + 40, 4 );
			out = static_cast < float > ( frame );

			return true;

		}

		default:

			return false;

	}

}

bool animation::channels_set ( world::world& in, world::entity one, uint32_t channel, float value ) {

	uint8_t* cell = nullptr;

	if ( !stock::is_finite ( value ) )
		return false;

	switch ( channel ) {

		case CHANNELS_X:
		case CHANNELS_Y: {

			if ( !( cell = world::world_write ( in, one, in.types.position ) ) && !( cell = world::world_write ( in, one, in.types.position_2d ) ) )
				cell = world::world_add ( in, one, in.types.position );

			if ( !cell )
				return false;

			double wide = static_cast < double > ( value );

			stock::bytes_copy ( cell + ( channel == CHANNELS_X ? 0 : 8 ), &wide, 8 );

			return true;

		}

		case CHANNELS_ANGLE:

			if ( !( cell = world::world_write ( in, one, in.types.rotation_2d ) ) )
				cell = world::world_add ( in, one, in.types.rotation_2d );

			if ( !cell )
				return false;

			stock::bytes_copy ( cell, &value, 4 );

			return true;

		case CHANNELS_SCALE_X:
		case CHANNELS_SCALE_Y:

			if ( !( cell = world::world_write ( in, one, in.types.scale ) ) && !( cell = world::world_write ( in, one, in.types.scale_2d ) ) )
				cell = world::world_add ( in, one, in.types.scale );

			if ( !cell )
				return false;

			stock::bytes_copy ( cell + ( channel == CHANNELS_SCALE_X ? 0 : 4 ), &value, 4 );

			return true;

		case CHANNELS_ALPHA:

			if ( !( cell = world::world_write ( in, one, in.types.sprite_2d ) ) )
				return false;

			stock::bytes_copy ( cell + 20, &value, 4 );

			return true;

		case CHANNELS_FRAME: {

			if ( !( cell = world::world_write ( in, one, in.types.sprite_2d ) ) )
				return false;

			uint32_t frame = stock::to_uint32 ( stock::round ( value ) );

			stock::bytes_copy ( cell + 40, &frame, 4 );

			return true;

		}

		default:

			return false;

	}

}

const char* animation::channels_picture ( const world::world& in, world::entity one ) {

	const uint8_t* cell = world::world_read ( in, one, in.types.sprite_2d );
	world::store_handle handle;

	if ( !cell )
		return nullptr;

	stock::bytes_copy ( &handle, cell, 8 );

	const char* letters = world::store_text ( in.data, handle );

	return letters ? letters : "";

}

bool animation::channels_picture_set ( world::world& in, world::entity one, const char* letters ) {

	uint8_t* cell = world::world_write ( in, one, in.types.sprite_2d );
	world::store_handle handle;

	if ( !cell )
		return false;

	stock::bytes_copy ( &handle, cell, 8 );

	const char* now = world::store_text ( in.data, handle );

	if ( stock::equal ( now ? now : "", letters ? letters : "" ) )
		return true;

	if ( !world::store_text_set ( in.data, handle, letters ? letters : "" ) )
		return false;

	stock::bytes_copy ( world::world_write ( in, one, in.types.sprite_2d ), &handle, 8 );

	return true;

}