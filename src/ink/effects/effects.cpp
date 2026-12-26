#include "ink/effects/effects.h"
#include "image/transfer/transfer.h"
#include "ink/mixing/mixing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"

void ink::effects_run ( const effect& with, float scale_x, float scale_y, int32_t width, int32_t height, paint_layer& into, effect_work& work ) {

	int32_t count = with.steps.count ( );

	if ( count == 0 )
		return;

	if ( work.made.count ( ) < count )
		work.made.resize ( count );

	for ( int32_t i = 0; i < count; i++ )
		effects_step ( with.steps [ i ], scale_x, scale_y, width, height, into, work, work.made [ i ] );

	stock::swap ( into.pixels, work.made [ count - 1 ].pixels );

}

void ink::effects_take ( const effect_step& step, int32_t which, const paint_layer& source, effect_work& work, paint_layer& out ) {

	int32_t count = source.pixels.count ( );

	if ( which == EFFECT_NOTHING ) {

		out.pixels.fill ( count, 0.0f );

		return;

	}

	out.pixels = which >= 0 ? work.made [ which ].pixels : source.pixels;

	for ( int32_t i = 0; i < count && which == EFFECT_SHADOW; i += 4 )
		out.pixels [ i ] = out.pixels [ i + 1 ] = out.pixels [ i + 2 ] = 0.0f;

	if ( step.light && which != EFFECT_SHADOW )
		effects_light ( out, true );

}

void ink::effects_light ( paint_layer& of, bool inward ) {

	float* at = of.pixels.data ( );

	for ( int32_t i = 0; i < of.pixels.count ( ); i += 4, at += 4 ) {

		float alpha = at [ 3 ];

		if ( alpha <= 0.0f )
			continue;

		for ( int32_t k = 0; k < 3; k++ ) {

			double value = stock::clamp ( static_cast < double > ( at [ k ] / alpha ), 0.0, 1.0 );

			if ( value > 0.0 && value < 1.0 )
				at [ k ] = static_cast < float > ( inward ? image::srgb_to_linear ( value ) : image::linear_to_srgb ( value ) ) * alpha;

		}

	}

}

void ink::effects_step ( const effect_step& step, float scale_x, float scale_y, int32_t width, int32_t height, const paint_layer& source, effect_work& work, paint_layer& out ) {

	const float* values = step.values;
	bool lit = step.light;

	if ( step.kind == effect_kind::FLOOD ) {

		out.pixels.resize ( source.pixels.count ( ) );

		for ( int32_t i = 0; i < out.pixels.count ( ); i++ )
			out.pixels [ i ] = ( i & 3 ) == 3 ? values [ 3 ] : values [ i & 3 ] * values [ 3 ];

		return;

	}

	if ( step.kind == effect_kind::MERGE ) {

		out.pixels.fill ( source.pixels.count ( ), 0.0f );

		for ( int32_t which : step.more ) {

			effects_take ( step, which, source, work, work.from );

			for ( int32_t i = 0; i < out.pixels.count ( ); i += 4 )
				mixing_lay ( mix_kind::NORMAL, work.from.pixels.data ( ) + i, 1.0f, out.pixels.data ( ) + i );

		}

	} else if ( step.kind == effect_kind::MOVE ) {

		effects_take ( step, step.from, source, work, work.from );
		effects_move ( values [ 0 ] * scale_x, values [ 1 ] * scale_y, width, height, work.from, out );

	} else {

		effects_take ( step, step.from, source, work, out );

		if ( step.kind == effect_kind::BLUR ) {

			effects_blur ( values [ 0 ] * scale_x, values [ 1 ] * scale_y, width, height, work, out );

		} else if ( step.kind == effect_kind::THIN || step.kind == effect_kind::THICK ) {

			effects_spread ( step.kind == effect_kind::THICK, stock::round_to_int32 ( stock::min ( values [ 0 ] * scale_x, 1.0f * EFFECTS_SPREAD_MOST ) ), stock::round_to_int32 ( stock::min ( values [ 1 ] * scale_y, 1.0f * EFFECTS_SPREAD_MOST ) ), width, height, work, out );

		} else if ( step.kind == effect_kind::COLORS || step.kind == effect_kind::CURVES ) {

			effects_colors ( step, out );

		} else if ( step.kind >= effect_kind::MIX && step.kind <= effect_kind::SUM ) {

			effects_take ( step, step.under, source, work, work.under );
			effects_join ( step, work.under, out );

		}

	}

	if ( lit )
		effects_light ( out, false );

}

void ink::effects_blur ( float across, float down, int32_t width, int32_t height, effect_work& work, paint_layer& of ) {

	if ( across > 0.0f ) {

		work.line.resize ( width * 4 );

		for ( int32_t y = 0; y < height; y++ ) {

			float* row = of.pixels.data ( ) + static_cast < int64_t > ( y ) * width * 4;

			effects_blur_lines ( across, width, 4, row, work.line.data ( ), work );

			for ( int32_t i = 0; i < width * 4; i++ )
				row [ i ] = work.line [ i ];

		}

	}

	if ( down > 0.0f ) {

		work.spare.resize ( of.pixels.count ( ) );

		effects_blur_lines ( down, height, width * 4, of.pixels.data ( ), work.spare.data ( ), work );
		stock::swap ( of.pixels, work.spare );

	}

}

void ink::effects_blur_lines ( float sigma, int32_t count, int32_t lanes, float* line, float* spare, effect_work& work ) {

	if ( sigma >= EFFECTS_BOX_LEAST ) {

		int32_t wide = static_cast < int32_t > ( stock::min ( sigma, EFFECTS_BLUR_MOST ) * 1.8799712f + 0.5f );
		int32_t half = wide / 2;
		int32_t less = wide % 2 == 0 ? half - 1 : half;

		effects_box ( half, less, count, lanes, line, spare, work.sums );
		effects_box ( less, half, count, lanes, spare, line, work.sums );
		effects_box ( half, half, count, lanes, line, spare, work.sums );

		return;

	}

	int32_t reach = static_cast < int32_t > ( stock::ceil ( sigma * EFFECTS_REACH ) );
	float whole = 0.0f;

	work.weights.clear ( );

	for ( int32_t i = -reach; i <= reach; i++ ) {

		float far = static_cast < float > ( i ) / sigma;

		work.weights.push ( stock::exp ( far * far * -0.5f ) );
		whole += work.weights.back ( );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		float* to = spare + static_cast < int64_t > ( i ) * lanes;

		for ( int32_t k = 0; k < lanes; k++ )
			to [ k ] = 0.0f;

		for ( int32_t near = stock::max ( -reach, -i ); near <= stock::min ( reach, count - 1 - i ); near++ ) {

			const float* from = line + static_cast < int64_t > ( i + near ) * lanes;
			float share = work.weights [ near + reach ] / whole;

			for ( int32_t k = 0; k < lanes; k++ )
				to [ k ] += from [ k ] * share;

		}

	}

}

void ink::effects_box ( int32_t before, int32_t after, int32_t count, int32_t lanes, const float* from, float* to, stock::list < float >& sums ) {

	float share = 1.0f / static_cast < float > ( before + after + 1 );

	sums.fill ( lanes, 0.0f );

	float* sum = sums.data ( );

	for ( int32_t i = -after; i < count; i++ ) {

		const float* comes = i + after < count ? from + static_cast < int64_t > ( i + after ) * lanes : nullptr;
		const float* goes = i > before ? from + static_cast < int64_t > ( i - before - 1 ) * lanes : nullptr;
		float* out = i >= 0 ? to + static_cast < int64_t > ( i ) * lanes : nullptr;

		for ( int32_t k = 0; k < lanes && comes; k++ )
			sum [ k ] += comes [ k ];

		for ( int32_t k = 0; k < lanes && goes; k++ )
			sum [ k ] -= goes [ k ];

		for ( int32_t k = 0; k < lanes && out; k++ )
			out [ k ] = sum [ k ] > 0.0f ? sum [ k ] * share : 0.0f;

	}

}

void ink::effects_spread ( bool thick, int32_t across, int32_t down, int32_t width, int32_t height, effect_work& work, paint_layer& of ) {

	for ( int32_t turn = 0; turn < 2; turn++ ) {

		int32_t reach = turn == 0 ? across : down;
		int32_t count = turn == 0 ? width : height;
		int32_t lines = turn == 0 ? height : width;
		int64_t step = turn == 0 ? 4 : static_cast < int64_t > ( width ) * 4;
		int64_t stride = turn == 0 ? static_cast < int64_t > ( width ) * 4 : 4;

		if ( reach <= 0 )
			continue;

		work.line.resize ( count );

		for ( int32_t i = 0; i < lines * 4; i++ ) {

			float* at = of.pixels.data ( ) + ( i / 4 ) * stride + ( i & 3 );

			for ( int32_t k = 0; k < count; k++ )
				work.line [ k ] = at [ k * step ];

			for ( int32_t k = 0; k < count; k++ ) {

				float best = !thick && ( k < reach || k + reach >= count ) ? 0.0f : work.line [ k ];

				for ( int32_t near = stock::max ( 0, k - reach ); near <= stock::min ( count - 1, k + reach ); near++ )
					best = thick ? stock::max ( best, work.line [ near ] ) : stock::min ( best, work.line [ near ] );

				at [ k * step ] = best;

			}

		}

	}

}

void ink::effects_move ( float across, float down, int32_t width, int32_t height, const paint_layer& from, paint_layer& out ) {

	float whole_x = stock::floor ( across );
	float whole_y = stock::floor ( down );
	float part_x = across - whole_x;
	float part_y = down - whole_y;

	out.pixels.fill ( from.pixels.count ( ), 0.0f );

	if ( !( stock::abs ( whole_x ) < static_cast < float > ( width ) ) || !( stock::abs ( whole_y ) < static_cast < float > ( height ) ) )
		return;

	for ( int32_t corner = 0; corner < 4; corner++ ) {

		int32_t off_x = static_cast < int32_t > ( whole_x ) + ( corner & 1 );
		int32_t off_y = static_cast < int32_t > ( whole_y ) + ( corner >> 1 );
		float share = ( corner & 1 ? part_x : 1.0f - part_x ) * ( corner >> 1 ? part_y : 1.0f - part_y );

		for ( int32_t y = stock::max ( 0, off_y ); y < stock::min ( height, height + off_y ) && share > 0.0f; y++ ) {

			int32_t first = stock::max ( 0, off_x );
			int32_t last = stock::min ( width, width + off_x );
			const float* above = from.pixels.data ( ) + ( static_cast < int64_t > ( y - off_y ) * width + first - off_x ) * 4;
			float* to = out.pixels.data ( ) + ( static_cast < int64_t > ( y ) * width + first ) * 4;

			for ( int32_t i = 0; i < ( last - first ) * 4; i++ )
				to [ i ] += above [ i ] * share;

		}

	}

}

void ink::effects_colors ( const effect_step& step, paint_layer& of ) {

	float* at = of.pixels.data ( );

	for ( int32_t i = 0; i < of.pixels.count ( ); i += 4, at += 4 ) {

		float alpha = at [ 3 ];
		float plain [ 4 ] = { 0.0f, 0.0f, 0.0f, alpha };
		float made [ 4 ];

		for ( int32_t k = 0; k < 3 && alpha > 0.0f; k++ )
			plain [ k ] = at [ k ] / alpha;

		for ( int32_t k = 0; k < 4; k++ ) {

			if ( step.kind == effect_kind::COLORS ) {

				const float* row = step.values + k * 5;

				made [ k ] = row [ 0 ] * plain [ 0 ] + row [ 1 ] * plain [ 1 ] + row [ 2 ] * plain [ 2 ] + row [ 3 ] * plain [ 3 ] + row [ 4 ];

			} else {

				float place = stock::clamp ( plain [ k ], 0.0f, 1.0f ) * ( EFFECTS_CURVE - 1 );
				int32_t low = static_cast < int32_t > ( place );
				int32_t high = stock::min ( low + 1, EFFECTS_CURVE - 1 );
				const float* curve = step.curves.data ( ) + k * EFFECTS_CURVE;

				made [ k ] = curve [ low ] + ( curve [ high ] - curve [ low ] ) * ( place - static_cast < float > ( low ) );

			}

			made [ k ] = stock::clamp ( made [ k ], 0.0f, 1.0f );

		}

		for ( int32_t k = 0; k < 3; k++ )
			at [ k ] = made [ k ] * made [ 3 ];

		at [ 3 ] = made [ 3 ];

	}

}

void ink::effects_join ( const effect_step& step, const paint_layer& under, paint_layer& of ) {

	float* at = of.pixels.data ( );
	const float* below = under.pixels.data ( );

	for ( int32_t i = 0; i < of.pixels.count ( ); i += 4, at += 4, below += 4 ) {

		float made [ 4 ] = { below [ 0 ], below [ 1 ], below [ 2 ], below [ 3 ] };
		float above = at [ 3 ];
		float over = below [ 3 ];
		float keep = step.kind == effect_kind::INSIDE || step.kind == effect_kind::ATOP ? over : 1.0f - over;
		float rest = step.kind == effect_kind::ATOP || step.kind == effect_kind::EITHER ? 1.0f - above : 0.0f;

		if ( step.kind == effect_kind::MIX || step.kind == effect_kind::OVER ) {

			mixing_lay ( step.kind == effect_kind::MIX ? step.mix : mix_kind::NORMAL, at, 1.0f, made );

		} else if ( step.kind == effect_kind::SUM ) {

			for ( int32_t k = 3; k >= 0; k-- )
				made [ k ] = stock::clamp ( step.values [ 0 ] * at [ k ] * below [ k ] + step.values [ 1 ] * at [ k ] + step.values [ 2 ] * below [ k ] + step.values [ 3 ], 0.0f, k == 3 ? 1.0f : made [ 3 ] );

		} else {

			for ( int32_t k = 0; k < 4; k++ )
				made [ k ] = at [ k ] * keep + below [ k ] * rest;

		}

		for ( int32_t k = 0; k < 4; k++ )
			at [ k ] = made [ k ];

	}

}