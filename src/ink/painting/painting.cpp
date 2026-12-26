#include "ink/painting/painting.h"
#include "jobs/loops/loops.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"

bool ink::painting_run ( const drawing& of, int32_t width, int32_t height, uint8_t* rgba, jobs::pool* on ) {

	if ( width <= 0 || height <= 0 || width > PAINTING_SIDE_MOST || height > PAINTING_SIDE_MOST || !( of.width > 0.0f ) || !( of.height > 0.0f ) )
		return false;

	paint_job job;
	int32_t bands = ( height + PAINTING_BAND - 1 ) / PAINTING_BAND;

	job.of = &of;
	job.width = width;
	job.height = height;
	job.rgba = rgba;

	if ( on )
		jobs::parallel_for ( *on, bands, 1, [ & ] ( const jobs::piece& part ) { painting_bands ( job, static_cast < int32_t > ( part.begin ), static_cast < int32_t > ( part.end ) ); } );
	else
		painting_bands ( job, 0, bands );

	painting_edges ( width, height, rgba );

	return true;

}

void ink::painting_edges ( int32_t width, int32_t height, uint8_t* rgba ) {

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			uint8_t* at = rgba + ( static_cast < int64_t > ( y ) * width + x ) * 4;

			if ( at [ 3 ] != 0 )
				continue;

			for ( int32_t i = 0; i < 9; i++ ) {

				int32_t nx = x + i % 3 - 1;
				int32_t ny = y + i / 3 - 1;

				if ( nx < 0 || ny < 0 || nx >= width || ny >= height )
					continue;

				const uint8_t* beside = rgba + ( static_cast < int64_t > ( ny ) * width + nx ) * 4;

				if ( beside [ 3 ] == 0 )
					continue;

				at [ 0 ] = beside [ 0 ];
				at [ 1 ] = beside [ 1 ];
				at [ 2 ] = beside [ 2 ];

				break;

			}

		}

	}

}

void ink::painting_bands ( const paint_job& job, int32_t first, int32_t last ) {

	paint_work work;

	for ( int32_t i = first; i < last; i++ ) {

		sweep_box band;

		band.top = i * PAINTING_BAND;
		band.width = job.width;
		band.height = stock::min ( job.height - band.top, PAINTING_BAND );
		painting_band ( job, band, work );

	}

}

void ink::painting_band ( const paint_job& job, const sweep_box& band, paint_work& work ) {

	fonts::placement scale;
	int32_t depth = 0;
	int32_t values = band.width * band.height * 4;

	scale.xx = static_cast < float > ( job.width ) / job.of->width;
	scale.yy = static_cast < float > ( job.height ) / job.of->height;

	if ( work.layers.empty ( ) )
		work.layers.resize ( PAINTING_LAYERS_MOST + 1 );

	work.layers [ 0 ].pixels.fill ( values, 0.0f );

	for ( const item& one : job.of->items ) {

		if ( one.kind == item_kind::OPEN ) {

			depth++;

			if ( depth <= PAINTING_LAYERS_MOST )
				work.layers [ depth ].pixels.fill ( values, 0.0f );

			continue;

		}

		int32_t at = stock::min ( depth, PAINTING_LAYERS_MOST );

		if ( one.kind == item_kind::SHAPE ) {

			painting_shape ( one, scale, band, work, work.layers [ at ] );

			continue;

		}

		if ( depth > 0 && depth <= PAINTING_LAYERS_MOST ) {

			if ( one.cut >= 0 )
				painting_mask ( job.of->cuts [ one.cut ], scale, band, work );

			painting_lay ( work.layers [ depth ], one.opacity, one.cut >= 0 ? &work.mask : nullptr, work.layers [ depth - 1 ] );

		}

		depth = stock::max ( depth - 1, 0 );

	}

	const float* from = work.layers [ 0 ].pixels.data ( );
	uint8_t* to = job.rgba + static_cast < int64_t > ( band.top ) * job.width * 4;

	for ( int32_t i = 0; i < values; i += 4 ) {

		float alpha = from [ i + 3 ];
		float up = alpha > 0.0f ? 255.0f / alpha : 0.0f;

		for ( int32_t k = 0; k < 3; k++ )
			to [ i + k ] = static_cast < uint8_t > ( stock::min ( from [ i + k ] * up, 255.0f ) + 0.5f );

		to [ i + 3 ] = static_cast < uint8_t > ( stock::min ( alpha, 1.0f ) * 255.0f + 0.5f );

	}

}

void ink::painting_shape ( const item& one, const fonts::placement& scale, const sweep_box& band, paint_work& work, paint_layer& into ) {

	fonts::placement where = placement_joined ( scale, one.where );
	fonts::placement back;
	sweep_box box;

	if ( !placement_back ( scale, back ) )
		return;

	if ( one.fill.kind != paint_kind::NONE ) {

		sweeps_flatten ( one.line, where, SWEEPS_TOLERANCE, work.line );

		if ( sweeps_bounds ( work.line, band, box ) ) {

			sweeps_cover ( work.line, box, one.odd, work.cells, work.cover );
			painting_fill ( one.fill, back, box, band, work.cover, into );

		}

	}

	float size = placement_scale ( where );

	if ( one.stroke.kind == paint_kind::NONE || !( one.with.width > 0.0f ) || !( size > 0.0f ) )
		return;

	float tolerance = SWEEPS_TOLERANCE / size;

	sweeps_flatten ( one.line, fonts::placement ( ), tolerance, work.line );

	if ( !one.with.dashes.empty ( ) )
		sweeps_dash ( work.line, one.with, work.dashes );

	sweeps_stroke ( one.with.dashes.empty ( ) ? work.line : work.dashes, one.with, tolerance, work.swept );
	sweeps_place ( work.swept, where );

	if ( !sweeps_bounds ( work.swept, band, box ) )
		return;

	sweeps_cover ( work.swept, box, false, work.cells, work.cover );
	painting_fill ( one.stroke, back, box, band, work.cover, into );

}

void ink::painting_fill ( const paint& with, const fonts::placement& back, const sweep_box& box, const sweep_box& band, const stock::list < float >& cover, paint_layer& into ) {

	fonts::placement inward = placement_joined ( with.back, back );
	float color [ 4 ] = { with.color [ 0 ], with.color [ 1 ], with.color [ 2 ], with.color [ 3 ] };

	for ( int32_t y = 0; y < box.height; y++ ) {

		const float* covered = cover.data ( ) + static_cast < int64_t > ( y ) * box.width;
		float* to = into.pixels.data ( ) + ( static_cast < int64_t > ( box.top - band.top + y ) * band.width + box.left ) * 4;

		for ( int32_t x = 0; x < box.width; x++, to += 4 ) {

			if ( covered [ x ] <= 0.0f )
				continue;

			if ( with.kind != paint_kind::FLAT ) {

				fonts::point at = fonts::placement_apply ( inward, static_cast < float > ( box.left + x ) + 0.5f, static_cast < float > ( box.top + y ) + 0.5f );

				painting_color ( with, at.x, at.y, color );

			}

			float alpha = color [ 3 ] * with.strength * covered [ x ];
			float under = 1.0f - alpha;

			to [ 0 ] = color [ 0 ] * alpha + to [ 0 ] * under;
			to [ 1 ] = color [ 1 ] * alpha + to [ 1 ] * under;
			to [ 2 ] = color [ 2 ] * alpha + to [ 2 ] * under;
			to [ 3 ] = alpha + to [ 3 ] * under;

		}

	}

}

void ink::painting_color ( const paint& with, float x, float y, float* out ) {

	float along = 1.0f;

	if ( with.kind == paint_kind::LINE ) {

		float dx = with.to.x - with.from.x;
		float dy = with.to.y - with.from.y;
		float far = dx * dx + dy * dy;

		along = far > 0.0f ? ( ( x - with.from.x ) * dx + ( y - with.from.y ) * dy ) / far : 1.0f;

	} else if ( with.kind == paint_kind::TURN ) {

		float turn = stock::atan2 ( y - with.from.y, x - with.from.x ) * PAINTING_TURNS;
		float span = with.to.y - with.to.x;

		turn += turn < 0.0f ? 1.0f : 0.0f;
		along = span != 0.0f ? ( turn - with.to.x ) / span : turn < with.to.x ? 0.0f : 1.0f;

	} else {

		float dx = x - with.from.x;
		float dy = y - with.from.y;
		float qx = with.from.x - with.to.x;
		float qy = with.from.y - with.to.y;
		float a = dx * dx + dy * dy;
		float b = dx * qx + dy * qy;
		float c = qx * qx + qy * qy - with.radius * with.radius;
		float out_there = stock::sqrt ( stock::max ( b * b - a * c, 0.0f ) ) - b;

		along = a <= 0.0f ? 0.0f : out_there > 0.0f ? a / out_there : 1.0f;

	}

	if ( with.spread == paint_spread::REPEAT ) {

		along -= stock::floor ( along );

	} else if ( with.spread == paint_spread::MIRROR ) {

		along = stock::abs ( along ) - 2.0f * stock::floor ( stock::abs ( along ) * 0.5f );
		along = along > 1.0f ? 2.0f - along : along;

	}

	int32_t count = with.stops.count ( );
	int32_t next = 0;

	while ( next < count && with.stops [ next ].at <= along )
		next++;

	const paint_stop& high = with.stops [ stock::min ( next, count - 1 ) ];
	const paint_stop& low = with.stops [ stock::max ( next - 1, 0 ) ];
	float span = high.at - low.at;
	float share = span > 0.0f ? stock::clamp ( ( along - low.at ) / span, 0.0f, 1.0f ) : 0.0f;

	for ( int32_t i = 0; i < 4; i++ )
		out [ i ] = low.color [ i ] + ( high.color [ i ] - low.color [ i ] ) * share;

}

void ink::painting_mask ( const cutout& cut, const fonts::placement& scale, const sweep_box& band, paint_work& work ) {

	work.mask.fill ( band.width * band.height, 0.0f );

	for ( const cut_shape& one : cut.shapes ) {

		sweep_box box;

		sweeps_flatten ( one.line, placement_joined ( scale, one.where ), SWEEPS_TOLERANCE, work.line );

		if ( !sweeps_bounds ( work.line, band, box ) )
			continue;

		sweeps_cover ( work.line, box, one.odd, work.cells, work.cover );

		for ( int32_t y = 0; y < box.height; y++ ) {

			const float* covered = work.cover.data ( ) + static_cast < int64_t > ( y ) * box.width;
			float* to = work.mask.data ( ) + static_cast < int64_t > ( box.top - band.top + y ) * band.width + box.left;

			for ( int32_t x = 0; x < box.width; x++ )
				to [ x ] += covered [ x ] * ( 1.0f - to [ x ] );

		}

	}

}

void ink::painting_lay ( const paint_layer& from, float opacity, const stock::list < float >* mask, paint_layer& into ) {

	const float* above = from.pixels.data ( );
	float* to = into.pixels.data ( );
	int32_t pixels = into.pixels.count ( ) / 4;

	for ( int32_t i = 0; i < pixels; i++, above += 4, to += 4 ) {

		float share = mask ? opacity * ( *mask ) [ i ] : opacity;

		if ( share <= 0.0f || above [ 3 ] <= 0.0f )
			continue;

		float under = 1.0f - above [ 3 ] * share;

		for ( int32_t k = 0; k < 4; k++ )
			to [ k ] = above [ k ] * share + to [ k ] * under;

	}

}