#include "animation/channels/channels.h"
#include "animation/affine/affine.h"
#include "world/cells/cells.h"
#include "world/store/store.h"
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

	switch ( channel ) {

		case CHANNELS_X:
		case CHANNELS_Y: {

			lathe::position place;
			lathe::position_2d flat;

			if ( !world::cells_read ( in, one, in.types.position, place ) && world::cells_read ( in, one, in.types.position_2d, flat ) )
				place.value = { flat.value.x, flat.value.y, 0.0 };

			out = static_cast < float > ( channel == CHANNELS_X ? place.value.x : place.value.y );

			return true;

		}

		case CHANNELS_ANGLE: {

			lathe::rotation_2d flat;
			stock::quaternion turn;

			if ( !world::cells_read ( in, one, in.types.rotation_2d, flat ) && world::cells_read ( in, one, in.types.rotation, turn ) )
				flat.angle = affine_turn ( turn );

			out = flat.angle;

			return true;

		}

		case CHANNELS_SCALE_X:
		case CHANNELS_SCALE_Y: {

			lathe::scale size;
			lathe::scale_2d flat;

			if ( !world::cells_read ( in, one, in.types.scale, size ) && world::cells_read ( in, one, in.types.scale_2d, flat ) )
				size.value = { flat.value.x, flat.value.y, 1.0f };

			out = channel == CHANNELS_SCALE_X ? size.value.x : size.value.y;

			return true;

		}

		case CHANNELS_ALPHA:
		case CHANNELS_FRAME: {

			lathe::sprite_2d shown;

			if ( !world::cells_read ( in, one, in.types.sprite_2d, shown ) )
				return false;

			out = channel == CHANNELS_ALPHA ? shown.color.w : static_cast < float > ( shown.frame );

			return true;

		}

		default:

			return false;

	}

}

bool animation::channels_set ( world::world& in, world::entity one, uint32_t channel, float value ) {

	if ( !stock::is_finite ( value ) )
		return false;

	switch ( channel ) {

		case CHANNELS_X:
		case CHANNELS_Y: {

			lathe::position fresh;
			double wide = static_cast < double > ( value );

			if ( lathe::position* place = world::cells_edit < lathe::position > ( in, one, in.types.position ) ) {

				( channel == CHANNELS_X ? place->value.x : place->value.y ) = wide;

				return true;

			}

			if ( lathe::position_2d* flat = world::cells_edit < lathe::position_2d > ( in, one, in.types.position_2d ) ) {

				( channel == CHANNELS_X ? flat->value.x : flat->value.y ) = wide;

				return true;

			}

			( channel == CHANNELS_X ? fresh.value.x : fresh.value.y ) = wide;

			return world::cells_put ( in, one, in.types.position, fresh );

		}

		case CHANNELS_ANGLE:

			return world::cells_put ( in, one, in.types.rotation_2d, lathe::rotation_2d { value } );

		case CHANNELS_SCALE_X:
		case CHANNELS_SCALE_Y: {

			lathe::scale fresh;

			if ( lathe::scale* size = world::cells_edit < lathe::scale > ( in, one, in.types.scale ) ) {

				( channel == CHANNELS_SCALE_X ? size->value.x : size->value.y ) = value;

				return true;

			}

			if ( lathe::scale_2d* flat = world::cells_edit < lathe::scale_2d > ( in, one, in.types.scale_2d ) ) {

				( channel == CHANNELS_SCALE_X ? flat->value.x : flat->value.y ) = value;

				return true;

			}

			( channel == CHANNELS_SCALE_X ? fresh.value.x : fresh.value.y ) = value;

			return world::cells_put ( in, one, in.types.scale, fresh );

		}

		case CHANNELS_ALPHA:
		case CHANNELS_FRAME: {

			lathe::sprite_2d* shown = world::cells_edit < lathe::sprite_2d > ( in, one, in.types.sprite_2d );

			if ( !shown )
				return false;

			if ( channel == CHANNELS_ALPHA )
				shown->color.w = value;
			else
				shown->frame = stock::to_uint32 ( stock::round ( value ) );

			return true;

		}

		default:

			return false;

	}

}

const char* animation::channels_picture ( const world::world& in, world::entity one ) {

	lathe::sprite_2d shown;

	return world::cells_read ( in, one, in.types.sprite_2d, shown ) ? world::cells_text ( in, shown.picture ) : nullptr;

}

bool animation::channels_picture_set ( world::world& in, world::entity one, const char* letters ) {

	lathe::sprite_2d shown;

	if ( !world::cells_read ( in, one, in.types.sprite_2d, shown ) )
		return false;

	if ( stock::equal ( world::cells_text ( in, shown.picture ), letters ? letters : "" ) )
		return true;

	world::store_handle handle = world::cells_handle ( shown.picture );

	if ( !world::store_text_set ( in.data, handle, letters ? letters : "" ) )
		return false;

	world::cells_hold ( shown.picture, handle );

	return world::cells_write ( in, one, in.types.sprite_2d, shown );

}