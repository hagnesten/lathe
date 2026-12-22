#include "graphics/pieces/pieces.h"
#include "gpu/frames/frames.h"
#include "gpu/resources/resources.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

bool graphics::pieces_upload ( gpu::device on, gpu::commands list, gpu::texture to, int32_t width, int32_t height, int32_t levels, const live_piece& one ) {

	bool fine = true;

	for ( int32_t i = 0; fine && i < stock::min ( levels, one.levels.count ( ) ); i++ ) {

		gpu::texture_copy region;

		region.mip = i;
		region.x = one.x >> i;
		region.y = one.y >> i;
		region.width = stock::max ( one.width >> i, 1 );
		region.height = stock::max ( one.height >> i, 1 );
		region.row_pixels = region.width;
		region.rows = region.height;

		int64_t bytes = static_cast < int64_t > ( region.width ) * region.height * PIECES_TEXEL;

		if ( region.x + region.width > stock::max ( width >> i, 1 ) || region.y + region.height > stock::max ( height >> i, 1 ) )
			break;

		if ( one.levels [ i ].count ( ) < bytes )
			return false;

		gpu::upload_slice room = gpu::upload ( on, bytes );

		if ( !room.write )
			return false;

		stock::bytes_copy ( room.write, one.levels [ i ].data ( ), bytes );
		region.buffer_offset = room.offset;
		fine = gpu::copy_to_texture ( list, room.from, to, region );

	}

	return fine;

}