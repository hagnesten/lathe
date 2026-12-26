#include "image/inks/inks.h"
#include "image/curves/curves.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"

bool image::inks_open ( const uint8_t* bytes, int64_t size, inks_profile& out ) {

	inks_tag tag;

	out = inks_profile ( );

	if ( !bytes || size < INKS_HEAD + 4 || size > INKS_PROFILE_MOST || !stock::bytes_equal ( bytes + 36, "acsp", 4 ) || !stock::bytes_equal ( bytes + 16, "CMYK", 4 ) )
		return false;

	bool lab = stock::bytes_equal ( bytes + 20, "Lab ", 4 );

	if ( !lab && !stock::bytes_equal ( bytes + 20, "XYZ ", 4 ) )
		return false;

	if ( !inks_find ( bytes, size, "A2B0", tag ) && !inks_find ( bytes, size, "A2B1", tag ) )
		return false;

	bool narrow = stock::bytes_equal ( tag.at, "mft1", 4 );
	bool wide = stock::bytes_equal ( tag.at, "mft2", 4 );

	out.space = !lab ? inks_space::XYZ : wide ? inks_space::LAB_OLD : inks_space::LAB;

	if ( narrow || wide )
		out.ready = inks_open_tables ( tag, wide, out );
	else if ( stock::bytes_equal ( tag.at, "mAB ", 4 ) )
		out.ready = inks_open_stages ( tag, out );

	return out.ready;

}

bool image::inks_find ( const uint8_t* bytes, int64_t size, const char* name, inks_tag& out ) {

	uint32_t count = stock::read_be32 ( bytes + INKS_HEAD );

	if ( count > INKS_TAGS_MOST || INKS_HEAD + 4 + static_cast < int64_t > ( count ) * 12 > size )
		return false;

	for ( uint32_t i = 0; i < count; i++ ) {

		const uint8_t* line = bytes + INKS_HEAD + 4 + i * 12;
		int64_t at = stock::read_be32 ( line + 4 );
		int64_t length = stock::read_be32 ( line + 8 );

		if ( !stock::bytes_equal ( line, name, 4 ) || length < 32 || at > size || length > size - at )
			continue;

		out.at = bytes + at;
		out.size = length;

		return true;

	}

	return false;

}

bool image::inks_open_tables ( const inks_tag& tag, bool wide, inks_profile& out ) {

	int32_t bytes = wide ? 2 : 1;
	int64_t at = wide ? 52 : 48;
	float most = wide ? 65535.0f : 255.0f;

	if ( tag.size < at || tag.at [ 8 ] != INKS_COUNT || tag.at [ 9 ] != 3 )
		return false;

	int32_t before = wide ? stock::read_be16 ( tag.at + 48 ) : 256;
	int32_t after = wide ? stock::read_be16 ( tag.at + 50 ) : 256;
	int64_t cells = 3;

	for ( int32_t& one : out.grid ) {

		one = tag.at [ 10 ];
		cells *= one;

	}

	if ( before < 2 || before > INKS_SAMPLES || after < 2 || after > INKS_SAMPLES || tag.size - at < ( static_cast < int64_t > ( before ) * INKS_COUNT + cells + static_cast < int64_t > ( after ) * 3 ) * bytes )
		return false;

	auto read = [ & ] ( stock::list < float >& into, int32_t count ) {

		into.reserve ( count );

		for ( int32_t i = 0; i < count; i++, at += bytes )
			into.push ( static_cast < float > ( wide ? stock::read_be16 ( tag.at + at ) : tag.at [ at ] ) / most );

	};

	for ( stock::list < float >& one : out.before )
		read ( one, before );

	if ( !inks_grid ( tag.at + at, tag.size - at, bytes, out ) )
		return false;

	at += cells * bytes;

	for ( stock::list < float >& one : out.after )
		read ( one, after );

	return true;

}

bool image::inks_open_stages ( const inks_tag& tag, inks_profile& out ) {

	if ( tag.at [ 8 ] != INKS_COUNT || tag.at [ 9 ] != 3 )
		return false;

	int64_t last = stock::read_be32 ( tag.at + 12 );
	int64_t turn = stock::read_be32 ( tag.at + 16 );
	int64_t middle = stock::read_be32 ( tag.at + 20 );
	int64_t table = stock::read_be32 ( tag.at + 24 );
	int64_t first = stock::read_be32 ( tag.at + 28 );

	if ( table == 0 || table > tag.size - 20 || ( turn != 0 && turn > tag.size - 48 ) )
		return false;

	const uint8_t* cells = tag.at + table;

	for ( int32_t i = 0; i < INKS_COUNT; i++ )
		out.grid [ i ] = cells [ i ];

	if ( ( cells [ 16 ] != 1 && cells [ 16 ] != 2 ) || !inks_grid ( cells + 20, tag.size - table - 20, cells [ 16 ], out ) )
		return false;

	for ( int32_t i = 0; turn != 0 && i < 12; i++ )
		out.turn [ i ] = static_cast < float > ( inks_fixed ( tag.at + turn + i * 4 ) );

	return inks_curves ( tag, first, INKS_COUNT, out.before ) && inks_curves ( tag, middle, 3, out.middle ) && inks_curves ( tag, last, 3, out.after );

}

bool image::inks_grid ( const uint8_t* at, int64_t size, int32_t bytes, inks_profile& out ) {

	int64_t cells = 3;

	for ( int32_t one : out.grid ) {

		if ( one < 2 || cells > size )
			return false;

		cells *= one;

	}

	if ( cells * bytes > size )
		return false;

	out.table.resize ( static_cast < int32_t > ( cells ) );

	for ( int32_t i = 0; i < out.table.count ( ); i++ )
		out.table [ i ] = bytes == 2 ? static_cast < float > ( stock::read_be16 ( at + static_cast < int64_t > ( i ) * 2 ) ) / 65535.0f : static_cast < float > ( at [ i ] ) / 255.0f;

	return true;

}

bool image::inks_curves ( const inks_tag& tag, int64_t from, int32_t count, stock::list < float >* out ) {

	if ( from == 0 )
		return true;

	for ( int32_t i = 0; i < count; i++ )
		if ( !inks_curve ( tag, from, out [ i ] ) )
			return false;

	return true;

}

bool image::inks_curve ( const inks_tag& tag, int64_t& at, stock::list < float >& out ) {

	const int32_t shapes [ 5 ] = { 1, 3, 4, 5, 7 };
	double given [ 7 ] = { 1.0, 1.0, 0.0, 0.0, 0.0, 0.0, 0.0 };

	if ( at < 0 || at > tag.size - 12 )
		return false;

	const uint8_t* from = tag.at + at;
	bool shaped = stock::bytes_equal ( from, "para", 4 );
	int64_t room = tag.size - at - 12;
	int32_t shape = 0;

	if ( !shaped && !stock::bytes_equal ( from, "curv", 4 ) )
		return false;

	if ( shaped ) {

		shape = stock::read_be16 ( from + 8 );

		if ( shape > 4 || room < shapes [ shape ] * 4 )
			return false;

		for ( int32_t i = 0; i < shapes [ shape ]; i++ )
			given [ i ] = inks_fixed ( from + 12 + i * 4 );

		at += 12 + shapes [ shape ] * 4;

	} else {

		int64_t count = stock::read_be32 ( from + 8 );

		if ( count > INKS_SAMPLES * 16 || room < count * 2 )
			return false;

		at += ( 12 + count * 2 + 3 ) / 4 * 4;

		if ( count == 0 )
			return true;

		if ( count > 1 ) {

			for ( int64_t i = 0; i < count; i++ )
				out.push ( static_cast < float > ( stock::read_be16 ( from + 12 + i * 2 ) ) / 65535.0f );

			return true;

		}

		given [ 0 ] = static_cast < double > ( stock::read_be16 ( from + 12 ) ) / 256.0;

	}

	double knee = shape == 0 ? 0.0 : shape < 3 ? ( given [ 1 ] != 0.0 ? -given [ 2 ] / given [ 1 ] : 0.0 ) : given [ 4 ];
	double lift = shape == 2 ? given [ 3 ] : shape == 4 ? given [ 5 ] : 0.0;

	for ( int32_t i = 0; i < INKS_SAMPLES; i++ ) {

		double value = static_cast < double > ( i ) / static_cast < double > ( INKS_SAMPLES - 1 );
		double made = curve_power ( given [ 1 ] * value + given [ 2 ], given [ 0 ] ) + lift;

		if ( value < knee )
			made = shape == 2 ? given [ 3 ] : shape < 3 ? 0.0 : given [ 3 ] * value + given [ 6 ];

		out.push ( static_cast < float > ( stock::clamp ( made, 0.0, 1.0 ) ) );

	}

	return true;

}

double image::inks_fixed ( const uint8_t* at ) {

	return static_cast < double > ( static_cast < int32_t > ( stock::read_be32 ( at ) ) ) / 65536.0;

}

float image::inks_bend ( const stock::list < float >& curve, float value ) {

	value = value > 0.0f ? stock::min ( value, 1.0f ) : 0.0f;

	if ( curve.empty ( ) )
		return value;

	float place = value * static_cast < float > ( curve.count ( ) - 1 );
	int32_t at = stock::min ( static_cast < int32_t > ( place ), curve.count ( ) - 2 );
	float share = place - static_cast < float > ( at );

	return curve [ at ] + ( curve [ at + 1 ] - curve [ at ] ) * share;

}

void image::inks_linear ( const inks_profile& profile, const float* inks, float* linear ) {

	int32_t corner = 0;
	int32_t steps [ INKS_COUNT ] = { };
	float shares [ INKS_COUNT ] = { };
	float seen [ 3 ] = { };
	float turned [ 3 ] = { };
	float light [ 3 ] = { };

	for ( int32_t i = 0; i < INKS_COUNT; i++ ) {

		float place = inks_bend ( profile.before [ i ], inks [ i ] ) * static_cast < float > ( profile.grid [ i ] - 1 );
		int32_t at = stock::min ( static_cast < int32_t > ( place ), profile.grid [ i ] - 2 );

		shares [ i ] = place - static_cast < float > ( at );
		corner = corner * profile.grid [ i ] + at;

	}

	for ( int32_t i = INKS_COUNT - 1, step = 3; i >= 0; i-- ) {

		steps [ i ] = step;
		step *= profile.grid [ i ];

	}

	for ( int32_t which = 0; which < 1 << INKS_COUNT; which++ ) {

		int32_t place = corner * 3;
		float weight = 1.0f;

		for ( int32_t i = 0; i < INKS_COUNT; i++ ) {

			bool far = ( which >> i & 1 ) != 0;

			weight *= far ? shares [ i ] : 1.0f - shares [ i ];
			place += far ? steps [ i ] : 0;

		}

		if ( weight == 0.0f )
			continue;

		for ( int32_t k = 0; k < 3; k++ )
			seen [ k ] += profile.table [ place + k ] * weight;

	}

	for ( int32_t k = 0; k < 3; k++ )
		seen [ k ] = inks_bend ( profile.middle [ k ], seen [ k ] );

	for ( int32_t k = 0; k < 3; k++ )
		turned [ k ] = inks_bend ( profile.after [ k ], profile.turn [ k * 3 ] * seen [ 0 ] + profile.turn [ k * 3 + 1 ] * seen [ 1 ] + profile.turn [ k * 3 + 2 ] * seen [ 2 ] + profile.turn [ 9 + k ] );

	if ( profile.space == inks_space::XYZ ) {

		for ( int32_t k = 0; k < 3; k++ )
			light [ k ] = turned [ k ] * ( 65535.0f / 32768.0f );

	} else {

		bool old = profile.space == inks_space::LAB_OLD;
		float bright = turned [ 0 ] * ( old ? 6553500.0f / 65280.0f : 100.0f );
		float across = turned [ 1 ] * ( old ? 65535.0f / 256.0f : 255.0f ) - 128.0f;
		float along = turned [ 2 ] * ( old ? 65535.0f / 256.0f : 255.0f ) - 128.0f;

		inks_lab ( bright, across, along, linear );

		return;

	}

	inks_light ( light, linear );

}

void image::inks_lab ( float bright, float across, float along, float* linear ) {

	float middle = ( bright + 16.0f ) / 116.0f;
	const float bent [ 3 ] = { middle + across / 500.0f, middle, middle - along / 200.0f };
	const float white [ 3 ] = { 0.9642f, 1.0f, 0.8249f };
	float light [ 3 ];

	for ( int32_t k = 0; k < 3; k++ )
		light [ k ] = white [ k ] * ( bent [ k ] > 6.0f / 29.0f ? bent [ k ] * bent [ k ] * bent [ k ] : ( bent [ k ] - 4.0f / 29.0f ) * ( 108.0f / 841.0f ) );

	inks_light ( light, linear );

}

void image::inks_light ( const float* light, float* linear ) {

	linear [ 0 ] = 3.1338561f * light [ 0 ] - 1.6168667f * light [ 1 ] - 0.4906146f * light [ 2 ];
	linear [ 1 ] = -0.9787684f * light [ 0 ] + 1.9161415f * light [ 1 ] + 0.0334540f * light [ 2 ];
	linear [ 2 ] = 0.0719453f * light [ 0 ] - 0.2289914f * light [ 1 ] + 1.4052427f * light [ 2 ];

	for ( int32_t k = 0; k < 3; k++ )
		linear [ k ] = stock::clamp ( linear [ k ], 0.0f, 1.0f );

}

bool image::inks_gather ( const uint8_t* segment, int32_t size, stock::list < uint8_t >& out, int32_t& parts ) {

	if ( size < 14 || !stock::bytes_equal ( segment, "ICC_PROFILE", 12 ) )
		return false;

	if ( segment [ 12 ] != parts + 1 || out.count ( ) > INKS_PROFILE_MOST ) {

		parts = -1;
		out.clear ( );

		return false;

	}

	out.add ( segment + 14, size - 14 );
	parts++;

	return true;

}