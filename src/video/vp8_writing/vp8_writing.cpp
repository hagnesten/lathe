#include "video/vp8_writing/vp8_writing.h"
#include "image/webp/guessing/guessing.h"
#include "image/webp/softening/softening.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "video/waves/waves.h"

bool video::vp8_begin ( vp8_writer& of, int32_t width, int32_t height ) {

	if ( width <= 0 || height <= 0 || width > VP8_WRITING_SIDE_MOST || height > VP8_WRITING_SIDE_MOST )
		return false;

	of.width = width;
	of.height = height;
	of.across = ( width + 15 ) / 16;
	of.down = ( height + 15 ) / 16;
	of.started = false;

	for ( int32_t i = 0; i < 3; i++ ) {

		int32_t side = i == 0 ? 16 : 8;

		of.wanted [ i ].create ( of.across * side, of.down * side );
		of.before [ i ].create ( of.across * side, of.down * side );
		of.made [ i ].create ( of.across * side, of.down * side );

	}

	of.squares.clear ( );
	of.squares.resize ( of.across * of.down );
	of.moves.clear ( );
	of.moves.resize ( of.across * of.down );
	of.costs.begin ( );
	of.motion_prices = motion_costs ( );
	of.motion_prices.begin ( of.costs );

	return true;

}

image::webp_steps video::vp8_steps ( int32_t step ) {

	image::webp_steps made;
	int32_t first = image::webp_first_steps [ step ];
	int32_t other = image::webp_other_steps [ step ];

	made.luma [ 0 ] = first;
	made.luma [ 1 ] = other;
	made.mean [ 0 ] = first * 2;
	made.mean [ 1 ] = stock::max ( other * 155 / 100, 8 );
	made.chroma [ 0 ] = stock::min ( first, 132 );
	made.chroma [ 1 ] = other;

	return made;

}

bool video::vp8_write ( vp8_writer& of, const uint8_t* rgba, int32_t step, bool whole, jobs::pool& on, stock::list < uint8_t >& out ) {

	stock::list < token_counts > counted;
	coin_writer head;
	coin_writer parts [ VP8_WRITING_PARTS ];

	out.clear ( );

	if ( of.squares.empty ( ) )
		return false;

	step = stock::clamp ( step, 0, WEBP_STEPS - 1 );
	of.whole = whole || !of.started;
	of.started = true;
	of.steps = vp8_steps ( step );
	of.level = step * 3 / 8;

	if ( of.whole ) {

		of.odds.begin ( );

		for ( moved_square& one : of.moves )
			one = moved_square ( );

	}

	planes_colors ( rgba, of.width, of.height, on, of.wanted );
	jobs::parallel_waves ( on, of.across, of.down, 1, VP8_WRITING_GRAIN, [ & ] ( int32_t x, int32_t y ) { vp8_choose ( of, x, y ); } );

	if ( of.level > 0 )
		jobs::parallel_waves ( on, of.across, of.down, 2, VP8_WRITING_GRAIN, [ & ] ( int32_t x, int32_t y ) { vp8_soften ( of, x, y ); } );

	for ( int32_t i = 0; i < 3; i++ )
		planes_keep ( of.made [ i ], on, of.before [ i ] );

	counted.resize ( VP8_WRITING_PARTS );
	jobs::parallel_for ( on, VP8_WRITING_PARTS, 1, [ & ] ( const jobs::piece& part ) {

		for ( int32_t row = static_cast < int32_t > ( part.begin ); row < of.down; row += VP8_WRITING_PARTS )
			vp8_count ( of, row, counted [ static_cast < int32_t > ( part.begin ) ] );

	} );

	for ( int32_t i = 1; i < VP8_WRITING_PARTS; i++ )
		counted [ 0 ].add ( counted [ i ] );

	vp8_head_write ( of, step, counted [ 0 ], head );
	jobs::parallel_for ( on, VP8_WRITING_PARTS, 1, [ & ] ( const jobs::piece& part ) {

		coin_writer& into = parts [ part.begin ];

		for ( int32_t row = static_cast < int32_t > ( part.begin ); row < of.down; row += VP8_WRITING_PARTS )
			vp8_tokens ( of, row, [ & ] ( int32_t kind, int32_t band, int32_t near, int32_t i, bool set ) { into.put ( set, of.odds.of [ kind ] [ band ] [ near ] [ i ] ); }, [ & ] ( bool set, int32_t odds ) { into.put ( set, odds ); } );

		into.finish ( );

	} );

	if ( head.bytes.count ( ) >= VP8_WRITING_HEAD_MOST ) {

		of.started = false;

		return false;

	}

	uint32_t tag = ( of.whole ? 0u : 1u ) | 1u << 4 | static_cast < uint32_t > ( head.bytes.count ( ) ) << 5;
	uint8_t opening [ WEBP_LOSSY_HEAD ] = { static_cast < uint8_t > ( tag ), static_cast < uint8_t > ( tag >> 8 ), static_cast < uint8_t > ( tag >> 16 ), 0x9D, 0x01, 0x2A, static_cast < uint8_t > ( of.width ), static_cast < uint8_t > ( of.width >> 8 ), static_cast < uint8_t > ( of.height ), static_cast < uint8_t > ( of.height >> 8 ) };

	out.add ( opening, of.whole ? WEBP_LOSSY_HEAD : 3 );
	out.add ( head.bytes.data ( ), head.bytes.count ( ) );

	for ( int32_t i = 0; i + 1 < VP8_WRITING_PARTS; i++ )
		for ( int32_t shift = 0; shift < 24; shift += 8 )
			out.push ( static_cast < uint8_t > ( parts [ i ].bytes.count ( ) >> shift ) );

	for ( const coin_writer& one : parts )
		out.add ( one.bytes.data ( ), one.bytes.count ( ) );

	return true;

}

void video::vp8_choose ( vp8_writer& of, int32_t x, int32_t y ) {

	int32_t at = y * of.across + x;
	vp8_square& one = of.squares [ at ];
	moved_square& move = of.moves [ at ];
	int32_t moved = of.whole ? 0 : vp8_choose_moved ( of, x, y );
	int32_t bit = of.steps.luma [ 1 ] * 3 / 16;

	if ( of.whole || moved > VP8_WRITING_CLOSE ) {

		int32_t drawn = 0;
		image::webp_mode luma = vp8_choose_drawn ( of, x, y, 0, 1, drawn );

		if ( of.whole || drawn + bit * VP8_WRITING_DRAWN_BITS < moved ) {

			one.luma = luma;
			move = moved_square ( );

		}

	}

	if ( move.moved ) {

		for ( int32_t i = 0; i < 3; i++ ) {

			int32_t side = i == 0 ? 16 : 8;
			motion by = i == 0 ? move.by : motion { static_cast < int16_t > ( move.by.row / 2 ), static_cast < int16_t > ( move.by.column / 2 ) };

			motion_draw ( of.before [ i ], x * side, y * side, side, by, of.made [ i ].place ( x * side, y * side ), of.made [ i ].stride );

		}

	} else {

		int32_t apart = 0;

		one.chroma = vp8_choose_drawn ( of, x, y, 1, 2, apart );
		image::webp_guess_square ( of.made [ 0 ], x, y, 16, one.luma );
		image::webp_guess_square ( of.made [ 1 ], x, y, 8, one.chroma );
		image::webp_guess_square ( of.made [ 2 ], x, y, 8, one.chroma );

	}

	vp8_keep_left ( of, x, y );

}

int32_t video::vp8_choose_moved ( vp8_writer& of, int32_t x, int32_t y ) {

	int32_t at = y * of.across + x;
	vp8_square& one = of.squares [ at ];
	moved_square& move = of.moves [ at ];
	motion_limits limits = motion_bounds ( x, y, of.across, of.down );
	motion_search search;
	int32_t bit = of.steps.luma [ 1 ] * 3 / 16;

	one.guesses = motion_guess ( of.moves.data ( ), x, y, of.across, limits );

	const motion best = one.guesses.best;
	const motion starts [ 4 ] = { one.guesses.nearest, one.guesses.near, best, move.by };
	const int32_t reach = ( MOTION_SIZES - 1 ) * 2;

	search.before = &of.before [ 0 ];
	search.wanted = of.wanted [ 0 ].place ( x * 16, y * 16 );
	search.stride = of.wanted [ 0 ].stride;
	search.x = x * 16;
	search.y = y * 16;
	search.guesses = &one.guesses;
	search.costs = &of.motion_prices;
	search.limits = { stock::max ( limits.top, best.row - reach ), stock::min ( limits.bottom, best.row + reach ), stock::max ( limits.left, best.column - reach ), stock::min ( limits.right, best.column + reach ) };

	const motion ways [ MOTION_WAYS ] = { motion ( ), one.guesses.nearest, one.guesses.near, motion ( ) };
	int64_t least = 0;

	for ( int32_t i = 0; i < MOTION_WAYS; i++ ) {

		motion_way way = static_cast < motion_way > ( i );
		motion by = ways [ i ];

		if ( way == motion_way::FRESH ) {

			if ( least <= VP8_WRITING_STILL * 256 )
				break;

			search.bit = bit;
			by = search.find ( starts, 4 );

		}

		int64_t got = search.score ( by ) + static_cast < int64_t > ( bit ) * motion_way_cost ( of.costs, one.guesses, way );

		if ( i == 0 || got < least ) {

			least = got;
			one.way = way;
			move = { by, true };

		}

	}

	return static_cast < int32_t > ( least / 256 );

}

image::webp_mode video::vp8_choose_drawn ( vp8_writer& of, int32_t x, int32_t y, int32_t first, int32_t planes, int32_t& apart ) {

	int32_t side = first == 0 ? 16 : 8;
	image::webp_mode best = image::webp_mode::FLAT;

	for ( int32_t i = 0; i < static_cast < int32_t > ( image::webp_mode::SPLIT ); i++ ) {

		image::webp_mode mode = static_cast < image::webp_mode > ( i );
		int32_t sum = 0;

		for ( int32_t p = first; p < first + planes; p++ ) {

			image::webp_guess_square ( of.made [ p ], x, y, side, mode );
			sum += motion_apart ( of.wanted [ p ].place ( x * side, y * side ), of.wanted [ p ].stride, of.made [ p ].place ( x * side, y * side ), of.made [ p ].stride, side );

		}

		if ( i == 0 || sum < apart ) {

			apart = sum;
			best = mode;

		}

	}

	return best;

}

void video::vp8_keep_left ( vp8_writer& of, int32_t x, int32_t y ) {

	vp8_square& one = of.squares [ y * of.across + x ];
	float round = of.whole ? VP8_WRITING_ROUND_WHOLE : VP8_WRITING_ROUND_CHANGE;
	int16_t waves [ TOKENS_BLOCKS * 16 ] = { };

	one.filled = 0;

	for ( int32_t block = 0; block < TOKENS_BLOCKS; block++ ) {

		bool luma = block < 16;
		int32_t p = luma ? 0 : block < 20 ? 1 : 2;
		int32_t left = luma ? x * 16 + block % 4 * 4 : x * 8 + block % 2 * 4;
		int32_t top = luma ? y * 16 + block / 4 * 4 : y * 8 + block % 4 / 2 * 4;
		const int32_t* steps = block == 24 ? of.steps.mean : luma ? of.steps.luma : of.steps.chroma;

		if ( block < 24 )
			waves_forward ( of.wanted [ p ].place ( left, top ), of.wanted [ p ].stride, of.made [ p ].place ( left, top ), of.made [ p ].stride, waves + block * 16 );
		else
			waves_gather ( waves, waves + block * 16 );

		if ( waves_levels ( waves + block * 16, luma ? 1 : 0, steps, round, one.levels + block * 16 ) )
			one.filled |= 1u << block;

	}

	if ( one.filled == 0 )
		return;

	waves_values ( one.levels + 24 * 16, of.steps.mean, waves + 24 * 16 );

	for ( int32_t block = 0; block < 24; block++ )
		waves_values ( one.levels + block * 16, block < 16 ? of.steps.luma : of.steps.chroma, waves + block * 16 );

	image::webp_spread_means ( waves + 24 * 16, waves );

	for ( int32_t block = 0; block < 24; block++ ) {

		bool luma = block < 16;
		image::webp_plane& into = of.made [ luma ? 0 : block < 20 ? 1 : 2 ];

		image::webp_add_block ( waves + block * 16, luma ? into.place ( x * 16 + block % 4 * 4, y * 16 + block / 4 * 4 ) : into.place ( x * 8 + block % 2 * 4, y * 8 + block % 4 / 2 * 4 ), into.stride );

	}

}

void video::vp8_soften ( vp8_writer& of, int32_t x, int32_t y ) {

	image::webp_limits limits;

	limits.beside = of.level;
	limits.outer = ( of.level + 2 ) * 2 + of.level;
	limits.inner = of.level * 3;
	limits.busy = of.whole ? ( of.level >= 40 ? 2 : of.level >= 15 ? 1 : 0 ) : of.level >= 40 ? 3 : of.level >= 20 ? 2 : of.level >= 15 ? 1 : 0;

	for ( int32_t i = 0; i < 3; i++ )
		image::webp_soften_edges ( of.made [ i ], x, y, i == 0 ? 16 : 8, limits, false, of.squares [ y * of.across + x ].filled != 0 );

}

void video::vp8_count ( const vp8_writer& of, int32_t row, token_counts& out ) {

	vp8_tokens ( of, row, [ & ] ( int32_t kind, int32_t band, int32_t near, int32_t i, bool set ) { out.of [ kind ] [ band ] [ near ] [ i ] [ set ? 1 : 0 ]++; }, [ ] ( bool, int32_t ) { } );

}

void video::vp8_head_write ( vp8_writer& of, int32_t step, const token_counts& counts, coin_writer& out ) {

	int32_t filled = 0;
	int32_t moved = 0;

	for ( int32_t i = 0; i < of.squares.count ( ); i++ ) {

		filled += of.squares [ i ].filled != 0 ? 1 : 0;
		moved += of.moves [ i ].moved ? 1 : 0;

	}

	int32_t filled_odds = coins_odds ( filled, of.squares.count ( ) - filled );
	int32_t moved_odds = coins_odds ( of.squares.count ( ) - moved, moved );

	if ( of.whole )
		out.number ( 0, 2 );

	out.number ( 0, 2 );
	out.number ( static_cast < uint32_t > ( of.level ), 6 );
	out.number ( 0, 4 );
	out.number ( 3, 2 );
	out.number ( static_cast < uint32_t > ( step ), 7 );
	out.number ( 0, 5 );

	if ( !of.whole )
		out.number ( 0, 8 );

	out.number ( 1, 1 );

	if ( !of.whole )
		out.number ( 1, 1 );

	vp8_odds_write ( of, counts, out );
	out.number ( 1, 1 );
	out.number ( static_cast < uint32_t > ( filled_odds ), 8 );

	if ( !of.whole ) {

		out.number ( static_cast < uint32_t > ( moved_odds ), 8 );
		out.number ( 255, 8 );
		out.number ( 128, 8 );
		out.number ( 0, 2 );

		for ( const uint8_t ( &part ) [ MOTION_ODDS ] : motion_update_odds )
			for ( uint8_t odds : part )
				out.put ( false, odds );

	}

	for ( int32_t i = 0; i < of.squares.count ( ); i++ )
		vp8_square_write ( of, i, moved_odds, filled_odds, out );

	out.finish ( );

}

void video::vp8_odds_write ( vp8_writer& of, const token_counts& counts, coin_writer& out ) {

	for ( int32_t kind = 0; kind < WEBP_PLANES; kind++ ) {

		for ( int32_t band = 0; band < WEBP_BANDS; band++ ) {

			for ( int32_t near = 0; near < WEBP_NEIGHBORS; near++ ) {

				for ( int32_t i = 0; i < WEBP_TOKEN_ODDS; i++ ) {

					uint8_t better = 0;
					bool differs = tokens_differ ( counts, of.costs, of.odds, kind, band, near, i, better );

					out.put ( differs, image::webp_token_update_odds [ kind ] [ band ] [ near ] [ i ] );

					if ( !differs )
						continue;

					out.number ( better, 8 );
					of.odds.of [ kind ] [ band ] [ near ] [ i ] = better;

				}

			}

		}

	}

}

void video::vp8_square_write ( const vp8_writer& of, int32_t at, int32_t moved_odds, int32_t filled_odds, coin_writer& out ) {

	const vp8_square& one = of.squares [ at ];
	const moved_square& move = of.moves [ at ];

	out.put ( one.filled == 0, filled_odds );

	if ( !of.whole )
		out.put ( move.moved, moved_odds );

	if ( !move.moved )
		return vp8_modes_write ( one, of.whole, out );

	out.put ( false, 255 );
	motion_way_write ( one.guesses, one.way, out );

	if ( one.way == motion_way::FRESH )
		motion_change_write ( one.guesses.best, move.by, out );

}

void video::vp8_modes_write ( const vp8_square& one, bool whole, coin_writer& out ) {

	const uint8_t tints [ 2 ] [ 3 ] = { { 162, 101, 204 }, { 142, 114, 183 } };
	const uint8_t* tint = tints [ whole ? 1 : 0 ];
	bool slope = one.luma == image::webp_mode::SLOPE;
	bool across = one.luma == image::webp_mode::ACROSS;

	if ( whole ) {

		out.put ( true, 145 );
		out.put ( slope || across, 156 );
		out.put ( slope || across ? slope : one.luma == image::webp_mode::DOWN, slope || across ? 128 : 163 );

	} else {

		out.put ( one.luma != image::webp_mode::FLAT, 112 );

		if ( one.luma != image::webp_mode::FLAT ) {

			out.put ( slope, 86 );
			out.put ( across, slope ? 37 : 140 );

		}

	}

	out.put ( one.chroma != image::webp_mode::FLAT, tint [ 0 ] );

	if ( one.chroma == image::webp_mode::FLAT )
		return;

	out.put ( one.chroma != image::webp_mode::DOWN, tint [ 1 ] );

	if ( one.chroma != image::webp_mode::DOWN )
		out.put ( one.chroma == image::webp_mode::SLOPE, tint [ 2 ] );

}