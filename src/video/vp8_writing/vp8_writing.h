#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "image/webp/lossy/lossy.h"
#include "jobs/loops/loops.h"
#include "jobs/pool/pool.h"
#include "video/coins/coins.h"
#include "video/motion/motion.h"
#include "video/planes/planes.h"
#include "video/tokens/tokens.h"

#define VP8_WRITING_SIDE_MOST 16383
#define VP8_WRITING_PARTS 8
#define VP8_WRITING_HEAD_MOST 524288
#define VP8_WRITING_ROUND_WHOLE 0.4f
#define VP8_WRITING_ROUND_CHANGE 0.3f
#define VP8_WRITING_STILL 256
#define VP8_WRITING_CLOSE 768
#define VP8_WRITING_DRAWN_BITS 12
#define VP8_WRITING_GRAIN 2

namespace video {

	struct vp8_square {

		int16_t levels [ TOKENS_BLOCKS * 16 ] = { };
		uint32_t filled = 0;
		motion_guesses guesses;
		motion_way way = motion_way::STILL;
		image::webp_mode luma = image::webp_mode::FLAT;
		image::webp_mode chroma = image::webp_mode::FLAT;

	};

	struct vp8_writer {

		int32_t width = 0;
		int32_t height = 0;
		int32_t across = 0;
		int32_t down = 0;
		plane wanted [ 3 ];
		plane before [ 3 ];
		image::webp_plane made [ 3 ];
		stock::list < vp8_square > squares;
		stock::list < moved_square > moves;
		token_odds odds;
		coin_costs costs;
		motion_costs motion_prices;
		image::webp_steps steps;
		int32_t level = 0;
		bool whole = true;
		bool started = false;

	};

	bool vp8_begin ( vp8_writer& of, int32_t width, int32_t height );

	bool vp8_write ( vp8_writer& of, const uint8_t* rgba, int32_t step, bool whole, jobs::pool& on, stock::list < uint8_t >& out );

	image::webp_steps vp8_steps ( int32_t step );

	void vp8_choose ( vp8_writer& of, int32_t x, int32_t y );

	int32_t vp8_choose_moved ( vp8_writer& of, int32_t x, int32_t y );

	image::webp_mode vp8_choose_drawn ( vp8_writer& of, int32_t x, int32_t y, int32_t first, int32_t planes, int32_t& apart );

	void vp8_keep_left ( vp8_writer& of, int32_t x, int32_t y );

	void vp8_soften ( vp8_writer& of, int32_t x, int32_t y );

	void vp8_count ( const vp8_writer& of, int32_t row, token_counts& out );

	void vp8_head_write ( vp8_writer& of, int32_t step, const token_counts& counts, coin_writer& out );

	void vp8_odds_write ( vp8_writer& of, const token_counts& counts, coin_writer& out );

	void vp8_square_write ( const vp8_writer& of, int32_t at, int32_t moved_odds, int32_t filled_odds, coin_writer& out );

	void vp8_modes_write ( const vp8_square& one, bool whole, coin_writer& out );

	template < typename known, typename plain >
	void vp8_tokens ( const vp8_writer& of, int32_t row, const known& coin, const plain& raw ) {

		const uint32_t outside = 0;

		for ( int32_t x = 0; x < of.across; x++ ) {

			const vp8_square& one = of.squares [ row * of.across + x ];
			const uint32_t& above = row > 0 ? of.squares [ ( row - 1 ) * of.across + x ].filled : outside;
			const uint32_t& left = x > 0 ? of.squares [ row * of.across + x - 1 ].filled : outside;

			if ( one.filled == 0 )
				continue;

			for ( int32_t k = 0; k < TOKENS_BLOCKS; k++ ) {

				int32_t block = ( k + TOKENS_BLOCKS - 1 ) % TOKENS_BLOCKS;
				int32_t wide = block == 24 ? 1 : block < 16 ? 4 : 2;
				int32_t start = block == 24 ? 24 : block < 16 ? 0 : block < 20 ? 16 : 20;
				int32_t place = block - start;
				int32_t kind = block == 24 ? 1 : block < 16 ? 0 : 2;
				bool over = place >= wide ? ( one.filled >> ( block - wide ) & 1 ) != 0 : ( above >> ( block + wide * ( wide - 1 ) ) & 1 ) != 0;
				bool beside = place % wide > 0 ? ( one.filled >> ( block - 1 ) & 1 ) != 0 : ( left >> ( block + wide - 1 ) & 1 ) != 0;

				tokens_walk ( one.levels + block * 16, kind == 0 ? 1 : 0, ( over ? 1 : 0 ) + ( beside ? 1 : 0 ), [ & ] ( int32_t band, int32_t near, int32_t i, bool set ) { coin ( kind, band, near, i, set ); }, raw );

			}

		}

	}

	template < typename body >
	void vp8_waves ( const vp8_writer& of, int32_t lag, jobs::pool& on, const body& run ) {

		for ( int32_t wave = 0; wave < of.across + lag * ( of.down - 1 ); wave++ ) {

			int32_t first = wave < of.across ? 0 : ( wave - of.across ) / lag + 1;
			int32_t last = wave / lag < of.down ? wave / lag : of.down - 1;

			jobs::parallel_for ( on, last - first + 1, VP8_WRITING_GRAIN, [ & ] ( const jobs::piece& part ) {

				for ( int32_t y = first + static_cast < int32_t > ( part.begin ); y < first + part.end; y++ )
					run ( wave - y * lag, y );

			} );

		}

	}

}