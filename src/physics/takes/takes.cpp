#include "physics/takes/takes.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

double physics::takes_seconds ( const take& of ) {

	return static_cast < double > ( of.ticks ) * of.step;

}

void physics::takes_thin ( stock::list < take_key >& keys ) {

	stock::list < take_key > kept;
	int32_t from = 0;

	if ( keys.count ( ) < 3 )
		return;

	kept.push ( keys [ 0 ] );

	while ( from + 1 < keys.count ( ) ) {

		int32_t to = from + 1;

		while ( to + 1 < keys.count ( ) && to - from < TAKES_GAP_MOST && takes_between ( keys, from, to + 1 ) )
			to++;

		kept.push ( keys [ to ] );
		from = to;

	}

	keys = stock::move ( kept );

}

bool physics::takes_between ( const stock::list < take_key >& keys, int32_t from, int32_t to ) {

	const take_key& first = keys [ from ];
	const take_key& last = keys [ to ];

	for ( int32_t i = from + 1; i < to; i++ ) {

		float part = static_cast < float > ( keys [ i ].tick - first.tick ) / static_cast < float > ( last.tick - first.tick );
		stock::quaternion turned = stock::nlerp ( first.rotation, last.rotation, part ) * stock::conjugate ( keys [ i ].rotation );

		if ( stock::length ( stock::lerp ( first.position, last.position, part ) - keys [ i ].position ) > TAKES_NEAR )
			return false;

		if ( stock::length ( stock::vector3 { turned.x, turned.y, turned.z } ) > TAKES_TURNED )
			return false;

	}

	return true;

}

void physics::takes_settle ( const take_rough& from, take_soft& out ) {

	stock::vector3 most;

	out.frames = from.frames;
	out.values.clear ( );
	out.values.reserve ( from.points.count ( ) * 3 );

	for ( int32_t i = 0; i < from.points.count ( ); i++ ) {

		out.least = i == 0 ? from.points [ i ] : stock::min ( out.least, from.points [ i ] );
		most = i == 0 ? from.points [ i ] : stock::max ( most, from.points [ i ] );

	}

	out.size = most - out.least;

	auto put = [ & ] ( float value, float least, float size ) {

		out.values.push ( size > 0.0f ? static_cast < uint16_t > ( stock::clamp ( ( value - least ) / size, 0.0f, 1.0f ) * TAKES_STEPS + 0.5f ) : static_cast < uint16_t > ( 0 ) );

	};

	for ( stock::vector3 point : from.points ) {

		put ( point.x, out.least.x, out.size.x );
		put ( point.y, out.least.y, out.size.y );
		put ( point.z, out.least.z, out.size.z );

	}

}

bool physics::takes_pose ( const take_body& of, double tick, stock::vector3& position, stock::quaternion& rotation ) {

	if ( of.keys.empty ( ) )
		return false;

	int32_t at = stock::max ( takes_at ( of.keys, tick ), 0 );
	const take_key& first = of.keys [ at ];

	position = first.position;
	rotation = first.rotation;

	if ( at + 1 >= of.keys.count ( ) )
		return true;

	const take_key& next = of.keys [ at + 1 ];
	float part = static_cast < float > ( stock::clamp ( ( tick - static_cast < double > ( first.tick ) ) / static_cast < double > ( next.tick - first.tick ), 0.0, 1.0 ) );

	position = stock::lerp ( first.position, next.position, part );
	rotation = stock::nlerp ( first.rotation, next.rotation, part );

	return true;

}

const physics::take_mask* physics::takes_mask ( const take_body& of, double tick ) {

	int32_t at = takes_at ( of.masks, tick );

	return at < 0 ? nullptr : &of.masks [ at ];

}

const physics::take_rip* physics::takes_rip ( const take_soft& of, double tick ) {

	int32_t at = takes_at ( of.torn, tick );

	return at < 0 ? nullptr : &of.torn [ at ];

}

void physics::takes_points ( const take_soft& of, double tick, stock::list < stock::vector3 >& out ) {

	out.clear ( );

	if ( of.frames.empty ( ) )
		return;

	int32_t at = stock::max ( takes_at ( of.frames, tick ), 0 );
	const take_frame& first = of.frames [ at ];
	const take_frame& next = of.frames [ stock::min ( at + 1, of.frames.count ( ) - 1 ) ];
	bool alike = next.count == first.count && next.tick > first.tick;
	float part = alike ? static_cast < float > ( stock::clamp ( ( tick - static_cast < double > ( first.tick ) ) / static_cast < double > ( next.tick - first.tick ), 0.0, 1.0 ) ) : 0.0f;

	out.reserve ( first.count );

	for ( int32_t i = 0; i < first.count; i++ )
		out.push ( alike ? stock::lerp ( takes_point ( of, first, i ), takes_point ( of, next, i ), part ) : takes_point ( of, first, i ) );

}

stock::vector3 physics::takes_point ( const take_soft& of, const take_frame& in, int32_t point ) {

	const uint16_t* from = &of.values [ ( in.first + point ) * 3 ];

	return {
		of.least.x + of.size.x * ( static_cast < float > ( from [ 0 ] ) / TAKES_STEPS ),
		of.least.y + of.size.y * ( static_cast < float > ( from [ 1 ] ) / TAKES_STEPS ),
		of.least.z + of.size.z * ( static_cast < float > ( from [ 2 ] ) / TAKES_STEPS )
	};

}

bool physics::takes_write ( const take& from, stock::list < uint8_t >& out ) {

	stock::pack_writer body;
	const uint32_t head [ 2 ] = { TAKES_MAGIC, TAKES_VERSION };

	body.f64 ( from.step );
	body.varint ( static_cast < uint64_t > ( from.ticks ) );
	body.varint ( static_cast < uint64_t > ( from.bodies.count ( ) ) );

	for ( const take_body& one : from.bodies )
		takes_write_body ( one, body );

	body.varint ( static_cast < uint64_t > ( from.softs.count ( ) ) );

	for ( const take_soft& one : from.softs )
		takes_write_soft ( one, body );

	body.finish ( );

	int32_t size = body.bytes.count ( );

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( head ), 8 );
	out.add ( reinterpret_cast < const uint8_t* > ( &size ), 4 );

	return size <= TAKES_FILE_MOST && stock::deflate_append ( body.bytes.data ( ), size, out, stock::deflate_level::THOROUGH );

}

bool physics::takes_read ( const uint8_t* bytes, int64_t size, take& out, stock::text& why ) {

	uint32_t head [ 3 ] = { };
	stock::list < uint8_t > open;
	int32_t count = 0;

	out = take ( );

	if ( size >= TAKES_HEAD_BYTES )
		stock::bytes_copy ( head, bytes, TAKES_HEAD_BYTES );

	if ( head [ 0 ] != TAKES_MAGIC ) {

		why = stock::text ( "it is not a take" );

		return false;

	}

	if ( head [ 1 ] != TAKES_VERSION ) {

		why = stock::text ( "it was written by another version of Lathe; record it again" );

		return false;

	}

	why = stock::text ( "the file is damaged" );

	if ( head [ 2 ] > TAKES_FILE_MOST || stock::inflate ( bytes + TAKES_HEAD_BYTES, size - TAKES_HEAD_BYTES, open, head [ 2 ] ) != stock::inflate_error::NONE || open.count ( ) != static_cast < int32_t > ( head [ 2 ] ) )
		return false;

	stock::pack_reader in ( open.data ( ), open.count ( ) );

	out.step = in.f64 ( );

	if ( !( out.step > 0.0 ) || !stock::is_finite ( out.step ) || !takes_read_count ( in, TAKES_TICKS_MOST, out.ticks ) || !takes_read_count ( in, TAKES_TRACKS_MOST, count ) )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		if ( !takes_read_body ( in, out, out.bodies.emplace ( ) ) )
			return false;

	if ( !takes_read_count ( in, TAKES_TRACKS_MOST, count ) )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		if ( !takes_read_soft ( in, out, out.softs.emplace ( ) ) )
			return false;

	if ( in.failed )
		return false;

	why = stock::text ( );

	return true;

}

void physics::takes_write_body ( const take_body& from, stock::pack_writer& out ) {

	int32_t tick = 0;

	takes_write_text ( from.path, out );
	out.signed_varint ( from.from );
	out.varint ( static_cast < uint64_t > ( from.born ) );
	out.varint ( static_cast < uint64_t > ( from.gone ) );
	out.u8 ( from.moves ? 1 : 0 );
	takes_write_vector ( from.hit, out );
	takes_write_vector ( from.middle, out );
	out.varint ( static_cast < uint64_t > ( from.keys.count ( ) ) );

	for ( const take_key& key : from.keys ) {

		out.varint ( static_cast < uint64_t > ( key.tick - tick ) );
		takes_write_vector ( key.position, out );
		out.f32 ( key.rotation.x );
		out.f32 ( key.rotation.y );
		out.f32 ( key.rotation.z );
		out.f32 ( key.rotation.w );
		tick = key.tick;

	}

	tick = 0;
	out.varint ( static_cast < uint64_t > ( from.masks.count ( ) ) );

	for ( const take_mask& mask : from.masks ) {

		out.varint ( static_cast < uint64_t > ( mask.tick - tick ) );
		out.raw ( mask.held, sizeof ( mask.held ) );
		tick = mask.tick;

	}

}

bool physics::takes_read_body ( stock::pack_reader& in, const take& of, take_body& out ) {

	int32_t count = 0;
	int32_t tick = 0;
	int32_t gap = 0;

	if ( !takes_read_text ( in, out.path ) )
		return false;

	int64_t from = in.signed_varint ( );

	if ( from < -1 || from >= of.bodies.count ( ) - 1 || !takes_read_count ( in, of.ticks, out.born ) || !takes_read_count ( in, of.ticks + 1, out.gone ) )
		return false;

	out.from = static_cast < int32_t > ( from );
	out.moves = in.u8 ( ) != 0;
	out.hit = takes_read_vector ( in );
	out.middle = takes_read_vector ( in );

	if ( !takes_read_count ( in, of.ticks + 1, count ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		take_key& key = out.keys.emplace ( );

		if ( !takes_read_count ( in, of.ticks - tick, gap ) || ( i > 0 && gap == 0 ) )
			return false;

		tick += gap;
		key.tick = tick;
		key.position = takes_read_vector ( in );
		key.rotation.x = in.f32 ( );
		key.rotation.y = in.f32 ( );
		key.rotation.z = in.f32 ( );
		key.rotation.w = in.f32 ( );

		float size = key.rotation.x * key.rotation.x + key.rotation.y * key.rotation.y + key.rotation.z * key.rotation.z + key.rotation.w * key.rotation.w;

		if ( !stock::is_finite ( stock::length ( key.position ) ) || !( stock::abs ( size - 1.0f ) < 0.01f ) )
			return false;

	}

	tick = 0;

	if ( !takes_read_count ( in, of.ticks + 1, count ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		take_mask& mask = out.masks.emplace ( );

		if ( !takes_read_count ( in, of.ticks - tick, gap ) || ( i > 0 && gap == 0 ) || !in.raw ( mask.held, sizeof ( mask.held ) ) )
			return false;

		tick += gap;
		mask.tick = tick;

	}

	return !in.failed && !out.keys.empty ( );

}

void physics::takes_write_soft ( const take_soft& from, stock::pack_writer& out ) {

	int32_t tick = 0;

	takes_write_text ( from.path, out );
	takes_write_vector ( from.least, out );
	takes_write_vector ( from.size, out );
	out.varint ( static_cast < uint64_t > ( from.rips.splits.count ( ) ) );

	for ( int32_t split : from.rips.splits )
		out.varint ( static_cast < uint64_t > ( split ) );

	out.varint ( static_cast < uint64_t > ( from.rips.tears.count ( ) ) );

	for ( const soft_tear& tear : from.rips.tears ) {

		out.varint ( static_cast < uint64_t > ( tear.corner ) );
		out.varint ( static_cast < uint64_t > ( tear.point ) );

	}

	out.varint ( static_cast < uint64_t > ( from.torn.count ( ) ) );

	for ( const take_rip& rip : from.torn ) {

		out.varint ( static_cast < uint64_t > ( rip.tick - tick ) );
		out.varint ( static_cast < uint64_t > ( rip.splits ) );
		out.varint ( static_cast < uint64_t > ( rip.tears ) );
		tick = rip.tick;

	}

	tick = 0;
	out.varint ( static_cast < uint64_t > ( from.frames.count ( ) ) );

	for ( int32_t f = 0; f < from.frames.count ( ); f++ ) {

		const take_frame& frame = from.frames [ f ];
		int32_t known = f > 0 ? from.frames [ f - 1 ].count * 3 : 0;
		int32_t before = f > 0 ? from.frames [ f - 1 ].first * 3 : 0;

		out.varint ( static_cast < uint64_t > ( frame.tick - tick ) );
		out.varint ( static_cast < uint64_t > ( frame.count ) );
		tick = frame.tick;

		for ( int32_t i = 0; i < frame.count * 3; i++ )
			out.signed_varint ( static_cast < int64_t > ( from.values [ frame.first * 3 + i ] ) - ( i < known ? static_cast < int64_t > ( from.values [ before + i ] ) : 0 ) );

	}

}

bool physics::takes_read_soft ( stock::pack_reader& in, const take& of, take_soft& out ) {

	int32_t count = 0;
	int32_t tick = 0;
	int32_t gap = 0;

	if ( !takes_read_text ( in, out.path ) )
		return false;

	out.least = takes_read_vector ( in );
	out.size = takes_read_vector ( in );

	if ( !stock::is_finite ( stock::length ( out.least ) ) || !stock::is_finite ( stock::length ( out.size ) ) || !takes_read_count ( in, in.left_bytes ( ), count ) )
		return false;

	for ( int32_t i = 0; i < count; i++ )
		if ( !takes_read_count ( in, FORMS_POINTS_MOST, out.rips.splits.emplace ( ) ) )
			return false;

	if ( !takes_read_count ( in, in.left_bytes ( ), count ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		soft_tear& tear = out.rips.tears.emplace ( );

		if ( !takes_read_count ( in, TAKES_FILE_MOST, tear.corner ) || !takes_read_count ( in, FORMS_POINTS_MOST, tear.point ) )
			return false;

	}

	if ( !takes_read_count ( in, of.ticks + 1, count ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		take_rip& rip = out.torn.emplace ( );

		if ( !takes_read_count ( in, of.ticks - tick, gap ) || !takes_read_count ( in, out.rips.splits.count ( ), rip.splits ) || !takes_read_count ( in, out.rips.tears.count ( ), rip.tears ) )
			return false;

		tick += gap;
		rip.tick = tick;

	}

	tick = 0;

	if ( !takes_read_count ( in, of.ticks + 1, count ) )
		return false;

	for ( int32_t f = 0; f < count; f++ ) {

		take_frame frame;
		int32_t before = f > 0 ? out.frames [ f - 1 ].first * 3 : 0;
		int32_t known = f > 0 ? out.frames [ f - 1 ].count * 3 : 0;

		if ( !takes_read_count ( in, of.ticks - tick, gap ) || ( f > 0 && gap == 0 ) || !takes_read_count ( in, stock::min ( FORMS_POINTS_MOST, in.left_bytes ( ) / 3 ), frame.count ) )
			return false;

		tick += gap;
		frame.tick = tick;
		frame.first = out.values.count ( ) / 3;

		for ( int32_t i = 0; i < frame.count * 3; i++ ) {

			int64_t value = in.signed_varint ( ) + ( i < known ? static_cast < int64_t > ( out.values [ before + i ] ) : 0 );

			if ( value < 0 || value > 65535 )
				return false;

			out.values.push ( static_cast < uint16_t > ( value ) );

		}

		out.frames.push ( frame );

	}

	return !in.failed && !out.frames.empty ( );

}

void physics::takes_write_vector ( stock::vector3 from, stock::pack_writer& out ) {

	out.f32 ( from.x );
	out.f32 ( from.y );
	out.f32 ( from.z );

}

stock::vector3 physics::takes_read_vector ( stock::pack_reader& in ) {

	stock::vector3 made;

	made.x = in.f32 ( );
	made.y = in.f32 ( );
	made.z = in.f32 ( );

	return made;

}

void physics::takes_write_text ( const stock::text& from, stock::pack_writer& out ) {

	out.varint ( static_cast < uint64_t > ( from.size ( ) ) );
	out.raw ( from.get ( ), from.size ( ) );

}

bool physics::takes_read_text ( stock::pack_reader& in, stock::text& out ) {

	int32_t size = 0;
	stock::list < char > letters;

	if ( !takes_read_count ( in, in.left_bytes ( ), size ) )
		return false;

	letters.resize ( size );

	if ( !in.raw ( letters.data ( ), size ) )
		return false;

	out = stock::text ( letters.data ( ), size );

	return true;

}

bool physics::takes_read_count ( stock::pack_reader& in, int32_t most, int32_t& out ) {

	uint64_t count = in.varint ( );

	if ( in.failed || most < 0 || count > static_cast < uint64_t > ( most ) )
		return false;

	out = static_cast < int32_t > ( count );

	return true;

}