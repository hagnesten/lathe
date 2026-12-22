#include "graphics/sheaves/sheaves.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

int32_t graphics::sheaves_take ( sheaf_shelf& shelf, gpu::device on, const sprite_sheaf& from, int64_t frame ) {

	int32_t oldest = -1;

	for ( int32_t i = 0; i < shelf.slots.count ( ); i++ ) {

		sheaf_slot& slot = shelf.slots [ i ];

		if ( slot.stamp == from.stamp ) {

			slot.used = frame;

			return i;

		}

		if ( slot.used != frame && ( oldest < 0 || slot.stamp == from.before || ( shelf.slots [ oldest ].stamp != from.before && slot.used < shelf.slots [ oldest ].used ) ) )
			oldest = i;

	}

	if ( oldest < 0 ) {

		shelf.slots.push ( sheaf_slot ( ) );
		oldest = shelf.slots.count ( ) - 1;

	}

	sheaf_slot& slot = shelf.slots [ oldest ];
	bool follows = slot.stamp != 0 && slot.stamp == from.before && static_cast < int64_t > ( from.count ) * SPRITE_INSTANCE_BYTES <= slot.capacity;

	if ( !follows )
		slot.pictures.clear ( );

	if ( !sheaves_send ( shelf, slot, on, from, follows ? from.dirty_first : 0, follows ? from.dirty_count : from.count ) ) {

		slot.stamp = 0;

		return -1;

	}

	slot.stamp = from.stamp;
	slot.used = frame;

	return oldest;

}

bool graphics::sheaves_send ( sheaf_shelf& shelf, sheaf_slot& slot, gpu::device on, const sprite_sheaf& from, int32_t first, int32_t count ) {

	int64_t whole = static_cast < int64_t > ( from.count ) * SPRITE_INSTANCE_BYTES;

	slot.waiting_bytes = 0;

	if ( count <= 0 )
		return true;

	if ( whole > slot.capacity ) {

		gpu::buffer_desc desc;

		desc.size = stock::max ( slot.capacity * 2, whole );
		desc.uses = GPU_BUFFER_VERTEX | GPU_BUFFER_COPY_TARGET;
		desc.name = "sprite sheaf";
		gpu::buffer_destroy ( on, slot.buffer );
		slot.buffer = gpu::buffer_make ( on, desc );
		slot.capacity = slot.buffer.value ? desc.size : 0;

	}

	slot.waiting = gpu::upload ( on, static_cast < int64_t > ( count ) * SPRITE_INSTANCE_BYTES );

	if ( !slot.buffer.value || !slot.waiting.write )
		return false;

	slot.waiting_at = static_cast < int64_t > ( first ) * SPRITE_INSTANCE_BYTES;
	slot.waiting_bytes = static_cast < int64_t > ( count ) * SPRITE_INSTANCE_BYTES;
	stock::bytes_copy ( slot.waiting.write, from.instances + first, slot.waiting_bytes );
	shelf.sent += count;

	return true;

}

bool graphics::sheaves_upload ( sheaf_shelf& shelf, gpu::commands list ) {

	bool fine = true;

	for ( sheaf_slot& slot : shelf.slots ) {

		if ( slot.waiting_bytes == 0 )
			continue;

		fine = gpu::copy_buffer ( list, slot.waiting.from, slot.waiting.offset, slot.buffer, slot.waiting_at, slot.waiting_bytes ) && fine;
		slot.waiting_bytes = 0;

	}

	return fine;

}

void graphics::sheaves_settle ( sheaf_shelf& shelf, gpu::device on, int64_t frame, bool everything ) {

	for ( int32_t i = shelf.slots.count ( ) - 1; i >= 0; i-- ) {

		sheaf_slot& slot = shelf.slots [ i ];

		if ( !everything && frame - slot.used < SHEAVES_IDLE ) {

			if ( slot.waiting_bytes != 0 )
				slot.stamp = 0;

			slot.waiting_bytes = 0;

			continue;

		}

		gpu::buffer_destroy ( on, slot.buffer );
		shelf.slots.remove ( i );

	}

}