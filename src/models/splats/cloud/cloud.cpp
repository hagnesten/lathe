#include "models/splats/cloud/cloud.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/half/half.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

int32_t models::cloud_terms ( int32_t bands ) {

	return ( bands + 1 ) * ( bands + 1 ) - 1;

}

int32_t models::cloud_term_bytes ( int32_t bands ) {

	return ( cloud_terms ( bands ) * 3 + 3 ) / 4 * 4;

}

models::cloud_frame models::cloud_frame_make ( stock::vector3 across, stock::vector3 up, stock::vector3 forward ) {

	cloud_frame made;
	stock::matrix3 turned;
	float side = stock::dot ( stock::cross ( across, up ), forward ) < 0.0f ? -1.0f : 1.0f;

	turned.columns [ 0 ] = across * side;
	turned.columns [ 1 ] = up * side;
	turned.columns [ 2 ] = forward * side;
	made.across = across;
	made.up = up;
	made.forward = forward;
	made.turn = stock::from_matrix ( turned );
	made.plain = across.x == 1.0f && up.y == 1.0f && forward.z == 1.0f;

	for ( int32_t band = 1; band <= CLOUD_BANDS_MOST; band++ )
		cloud_band_turn ( made, band );

	return made;

}

stock::vector3 models::cloud_framed ( const cloud_frame& frame, stock::vector3 from ) {

	return frame.across * from.x + frame.up * from.y + frame.forward * from.z;

}

void models::cloud_waves ( int32_t band, stock::vector3 toward, float* out ) {

	float x = toward.x;
	float y = toward.y;
	float z = toward.z;

	if ( band == 1 ) {

		out [ 0 ] = -0.4886025119f * y;
		out [ 1 ] = 0.4886025119f * z;
		out [ 2 ] = -0.4886025119f * x;

	}

	if ( band == 2 ) {

		out [ 0 ] = 1.0925484306f * x * y;
		out [ 1 ] = -1.0925484306f * y * z;
		out [ 2 ] = 0.3153915653f * ( 2.0f * z * z - x * x - y * y );
		out [ 3 ] = -1.0925484306f * x * z;
		out [ 4 ] = 0.5462742153f * ( x * x - y * y );

	}

	if ( band == 3 ) {

		out [ 0 ] = -0.5900435899f * y * ( 3.0f * x * x - y * y );
		out [ 1 ] = 2.8906114426f * x * y * z;
		out [ 2 ] = -0.4570457995f * y * ( 4.0f * z * z - x * x - y * y );
		out [ 3 ] = 0.3731763326f * z * ( 2.0f * z * z - 3.0f * x * x - 3.0f * y * y );
		out [ 4 ] = -0.4570457995f * x * ( 4.0f * z * z - x * x - y * y );
		out [ 5 ] = 1.4453057213f * z * ( x * x - y * y );
		out [ 6 ] = -0.5900435899f * x * ( x * x - 3.0f * y * y );

	}

}

void models::cloud_band_turn ( cloud_frame& frame, int32_t band ) {

	int32_t count = band * 2 + 1;
	double rows [ 7 ] [ 14 ] = { };

	for ( int32_t i = 0; i < count; i++ ) {

		float level = 0.5f - 0.5f * static_cast < float > ( i ) / static_cast < float > ( count - 1 );
		float wide = stock::sqrt ( 1.0f - level * level );
		float angle = CLOUD_SPREAD * static_cast < float > ( i );
		stock::vector3 toward = { wide * stock::cos ( angle ), level, wide * stock::sin ( angle ) };
		stock::vector3 before = { stock::dot ( frame.across, toward ), stock::dot ( frame.up, toward ), stock::dot ( frame.forward, toward ) };
		float now [ 7 ] = { };
		float then [ 7 ] = { };

		cloud_waves ( band, toward, now );
		cloud_waves ( band, before, then );

		for ( int32_t k = 0; k < count; k++ ) {

			rows [ i ] [ k ] = static_cast < double > ( now [ k ] );
			rows [ i ] [ count + k ] = static_cast < double > ( then [ k ] );

		}

	}

	for ( int32_t c = 0; c < count; c++ ) {

		int32_t best = c;

		for ( int32_t i = c + 1; i < count; i++ )
			if ( stock::abs ( rows [ i ] [ c ] ) > stock::abs ( rows [ best ] [ c ] ) )
				best = i;

		for ( int32_t k = 0; k < count * 2; k++ )
			stock::swap ( rows [ c ] [ k ], rows [ best ] [ k ] );

		double by = rows [ c ] [ c ];

		for ( int32_t k = 0; k < count * 2; k++ )
			rows [ c ] [ k ] /= by;

		for ( int32_t i = 0; i < count; i++ ) {

			double share = i == c ? 0.0 : rows [ i ] [ c ];

			for ( int32_t k = 0; k < count * 2; k++ )
				rows [ i ] [ k ] -= rows [ c ] [ k ] * share;

		}

	}

	for ( int32_t i = 0; i < count; i++ )
		for ( int32_t k = 0; k < count; k++ )
			frame.bands [ band - 1 ] [ i * count + k ] = static_cast < float > ( rows [ i ] [ count + k ] );

}

float models::cloud_reach ( const cloud_frame& frame ) {

	float most = 1.0f;

	for ( int32_t band = 1; band <= CLOUD_BANDS_MOST; band++ ) {

		int32_t count = band * 2 + 1;

		for ( int32_t i = 0; i < count; i++ ) {

			float sum = 0.0f;

			for ( int32_t k = 0; k < count; k++ )
				sum += stock::abs ( frame.bands [ band - 1 ] [ i * count + k ] );

			most = stock::max ( most, sum );

		}

	}

	return most;

}

float models::cloud_logistic ( float value ) {

	return 1.0f / ( 1.0f + stock::exp ( -stock::clamp ( value, -80.0f, 80.0f ) ) );

}

uint32_t models::cloud_turn_pack ( stock::quaternion turn ) {

	const float parts [ 4 ] = { turn.x, turn.y, turn.z, turn.w };
	int32_t most = 0;

	for ( int32_t i = 1; i < 4; i++ )
		if ( stock::abs ( parts [ i ] ) > stock::abs ( parts [ most ] ) )
			most = i;

	float side = parts [ most ] < 0.0f ? -stock::sqrt_two_float : stock::sqrt_two_float;
	uint32_t bits = static_cast < uint32_t > ( most );

	for ( int32_t i = 0; i < 4; i++ )
		if ( i != most )
			bits = ( bits << 10 ) | static_cast < uint32_t > ( stock::clamp ( ( parts [ i ] * side * 0.5f + 0.5f ) * 1023.0f + 0.5f, 0.0f, 1023.0f ) );

	return bits;

}

stock::quaternion models::cloud_turn_open ( uint32_t bits ) {

	int32_t most = static_cast < int32_t > ( bits >> 30 );
	int32_t shift = 20;
	float parts [ 4 ] = { };
	float left = 1.0f;

	for ( int32_t i = 0; i < 4; i++ ) {

		if ( i == most )
			continue;

		parts [ i ] = ( static_cast < float > ( ( bits >> shift ) & 1023u ) / 1023.0f - 0.5f ) * stock::sqrt_two_float;
		left -= parts [ i ] * parts [ i ];
		shift -= 10;

	}

	parts [ most ] = stock::sqrt ( stock::max ( left, 0.0f ) );

	return { parts [ 0 ], parts [ 1 ], parts [ 2 ], parts [ 3 ] };

}

void models::cloud_push ( splat_cloud& cloud, const cloud_frame& frame, const cloud_raw& raw ) {

	cloud_dot made;
	float checked = raw.alpha + raw.turn.x + raw.turn.y + raw.turn.z + raw.turn.w;
	bool fine = true;

	cloud.told++;

	for ( int32_t c = 0; c < 3; c++ ) {

		fine = fine && stock::is_finite ( raw.place [ c ] ) && stock::abs ( raw.place [ c ] ) < CLOUD_PLACE_MOST;
		checked += raw.size [ c ] + raw.color [ c ];

	}

	if ( !fine || !stock::is_finite ( checked ) || raw.alpha < CLOUD_FAINT || cloud.dots.count ( ) >= CLOUD_DOTS_MOST ) {

		cloud.left_out++;

		return;

	}

	stock::vector3 placed = cloud_framed ( frame, { static_cast < float > ( raw.place [ 0 ] - cloud.origin [ 0 ] ), static_cast < float > ( raw.place [ 1 ] - cloud.origin [ 1 ] ), static_cast < float > ( raw.place [ 2 ] - cloud.origin [ 2 ] ) } );

	made.place [ 0 ] = placed.x;
	made.place [ 1 ] = placed.y;
	made.place [ 2 ] = placed.z;
	made.turn = cloud_turn_pack ( stock::normalize ( frame.turn * raw.turn ) );
	made.alpha = stock::half_from_float ( stock::min ( raw.alpha, 1.0f ) );

	for ( int32_t c = 0; c < 3; c++ ) {

		made.size [ c ] = stock::half_from_float ( stock::clamp ( raw.size [ c ], CLOUD_SIZE_LEAST, CLOUD_SIZE_MOST ) );
		made.color [ c ] = stock::half_from_float ( stock::clamp ( raw.color [ c ], -CLOUD_COLOR_MOST, CLOUD_COLOR_MOST ) );

	}

	cloud.dots.push ( made );

	if ( cloud.bands == 0 )
		return;

	uint8_t kept [ CLOUD_TERM_BYTES_MOST ] = { };
	int32_t first = 0;

	for ( int32_t band = 1; band <= cloud.bands; band++ ) {

		int32_t count = band * 2 + 1;
		const float* turned = frame.bands [ band - 1 ];

		for ( int32_t i = 0; i < count; i++ ) {

			for ( int32_t c = 0; c < 3; c++ ) {

				float sum = frame.plain ? raw.terms [ ( first + i ) * 3 + c ] : 0.0f;

				for ( int32_t k = 0; !frame.plain && k < count; k++ )
					sum += turned [ i * count + k ] * raw.terms [ ( first + k ) * 3 + c ];

				sum = stock::is_finite ( sum ) ? stock::clamp ( sum / cloud.terms_most, -1.0f, 1.0f ) : 0.0f;
				kept [ ( first + i ) * 3 + c ] = static_cast < uint8_t > ( sum * 127.0f + 128.5f );

			}

		}

		first += count;

	}

	cloud.terms.add ( kept, cloud_term_bytes ( cloud.bands ) );

}

bool models::cloud_finish ( splat_cloud& cloud, stock::text& why ) {

	if ( cloud.dots.empty ( ) ) {

		why = stock::text ( cloud.told > 0 ? "none of its points can be seen" : "it has no points" );

		return false;

	}

	cloud_edges ( cloud );

	if ( cloud.moved ) {

		stock::vector3 by = { ( cloud.low.x + cloud.high.x ) * 0.5f, cloud.low.y, ( cloud.low.z + cloud.high.z ) * 0.5f };

		for ( cloud_dot& dot : cloud.dots ) {

			dot.place [ 0 ] -= by.x;
			dot.place [ 1 ] -= by.y;
			dot.place [ 2 ] -= by.z;

		}

		cloud.low = cloud.low - by;
		cloud.high = cloud.high - by;
		cloud.whole_low = cloud.whole_low - by;
		cloud.whole_high = cloud.whole_high - by;

	}

	cloud_order ( cloud );
	cloud_space ( cloud );

	return true;

}

void models::cloud_edges ( splat_cloud& cloud ) {

	int32_t count = cloud.dots.count ( );
	int32_t step = ( count + CLOUD_SAMPLES - 1 ) / CLOUD_SAMPLES;
	float low [ 3 ] = { };
	float high [ 3 ] = { };
	float whole_low [ 3 ] = { };
	float whole_high [ 3 ] = { };

	for ( int32_t c = 0; c < 3; c++ ) {

		stock::list < float > along;

		whole_low [ c ] = cloud.dots [ 0 ].place [ c ];
		whole_high [ c ] = whole_low [ c ];

		for ( const cloud_dot& dot : cloud.dots ) {

			whole_low [ c ] = stock::min ( whole_low [ c ], dot.place [ c ] );
			whole_high [ c ] = stock::max ( whole_high [ c ], dot.place [ c ] );

		}

		for ( int32_t i = 0; i < count; i += step )
			along.push ( cloud.dots [ i ].place [ c ] );

		stock::sort_in_place ( along, cloud_below );

		int32_t off = cloud.kind == cloud_kind::SPLATS ? along.count ( ) / CLOUD_EDGE : 0;

		low [ c ] = off > 0 ? along [ off ] : whole_low [ c ];
		high [ c ] = off > 0 ? along [ along.count ( ) - 1 - off ] : whole_high [ c ];

	}

	cloud.low = { low [ 0 ], low [ 1 ], low [ 2 ] };
	cloud.high = { high [ 0 ], high [ 1 ], high [ 2 ] };
	cloud.whole_low = { whole_low [ 0 ], whole_low [ 1 ], whole_low [ 2 ] };
	cloud.whole_high = { whole_high [ 0 ], whole_high [ 1 ], whole_high [ 2 ] };

}

bool models::cloud_below ( const float& a, const float& b ) {

	return a < b;

}

uint64_t models::cloud_key ( const splat_cloud& cloud, const cloud_dot& dot ) {

	const float low [ 3 ] = { cloud.low.x, cloud.low.y, cloud.low.z };
	const float high [ 3 ] = { cloud.high.x, cloud.high.y, cloud.high.z };
	float wide = stock::max ( stock::max ( high [ 0 ] - low [ 0 ], high [ 1 ] - low [ 1 ] ), high [ 2 ] - low [ 2 ] );
	uint64_t key = 0;

	for ( int32_t c = 0; c < 3; c++ ) {

		float share = wide > 0.0f ? ( dot.place [ c ] - low [ c ] ) / wide : 0.0f;
		uint64_t bits = static_cast < uint64_t > ( stock::clamp ( share, 0.0f, 1.0f ) * CLOUD_STEPS );

		bits = ( bits | ( bits << 16 ) ) & 0x0000FF0000FFull;
		bits = ( bits | ( bits << 8 ) ) & 0x00F00F00F00Full;
		bits = ( bits | ( bits << 4 ) ) & 0x0C30C30C30C3ull;
		bits = ( bits | ( bits << 2 ) ) & 0x249249249249ull;
		key |= bits << c;

	}

	return key;

}

void models::cloud_order ( splat_cloud& cloud ) {

	stock::list < uint64_t > keys;
	stock::list < int32_t > places;
	stock::list < cloud_dot > dots;
	stock::list < uint8_t > terms;
	int32_t count = cloud.dots.count ( );
	int32_t each = cloud_term_bytes ( cloud.bands );

	keys.resize ( count );
	places.resize ( count );

	for ( int32_t i = 0; i < count; i++ ) {

		keys [ i ] = cloud_key ( cloud, cloud.dots [ i ] );
		places [ i ] = i;

	}

	stock::sort_by_keys ( keys, places );
	dots.resize ( count );
	terms.resize ( cloud.terms.count ( ) );

	for ( int32_t i = 0; i < count; i++ ) {

		dots [ i ] = cloud.dots [ places [ i ] ];

		if ( each > 0 )
			stock::bytes_copy ( terms.data ( ) + static_cast < int64_t > ( i ) * each, cloud.terms.data ( ) + static_cast < int64_t > ( places [ i ] ) * each, each );

	}

	cloud.dots = stock::move ( dots );
	cloud.terms = stock::move ( terms );

}

void models::cloud_space ( splat_cloud& cloud ) {

	stock::list < float > gaps;
	int32_t count = cloud.dots.count ( );
	int32_t step = ( count + CLOUD_SAMPLES - 1 ) / CLOUD_SAMPLES;

	for ( int32_t i = 1; i < count; i += step ) {

		const float* a = cloud.dots [ i - 1 ].place;
		const float* b = cloud.dots [ i ].place;
		float gap = stock::sqrt ( ( a [ 0 ] - b [ 0 ] ) * ( a [ 0 ] - b [ 0 ] ) + ( a [ 1 ] - b [ 1 ] ) * ( a [ 1 ] - b [ 1 ] ) + ( a [ 2 ] - b [ 2 ] ) * ( a [ 2 ] - b [ 2 ] ) );

		if ( gap > 0.0f && stock::is_finite ( gap ) )
			gaps.push ( gap );

	}

	stock::sort_in_place ( gaps, cloud_below );
	cloud.spacing = gaps.empty ( ) ? 0.01f : gaps [ gaps.count ( ) / 2 ];

}

stock::text models::cloud_words ( const splat_cloud& cloud ) {

	stock::writer out;

	out.number ( cloud.dots.count ( ) ).add ( cloud.kind == cloud_kind::SPLATS ? " splats" : " points" );

	if ( cloud.bands > 0 )
		out.add ( ", " ).number ( cloud.bands ).add ( cloud.bands == 1 ? " band of shine" : " bands of shine" );

	if ( cloud.left_out > 0 )
		out.add ( ", " ).number ( cloud.left_out ).add ( " left out" );

	return out.take ( );

}