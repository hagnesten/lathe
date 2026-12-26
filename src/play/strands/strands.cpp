#include "play/strands/strands.h"
#include "play/bodies/bodies.h"
#include "play/enclosing/enclosing.h"
#include "sdk/lathe/lathe.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "world/cells/cells.h"

void play::strands_settings ( const world::world& in, world::entity one, bool flat, strand_settings& out ) {

	auto take = [ & ] ( const auto& what ) {

		stock::bytes_copy ( &out.to, &what.to, 8 );
		out.length = what.length;
		out.pieces = static_cast < int32_t > ( stock::clamp ( what.pieces, 1u, static_cast < uint32_t > ( STRANDS_PIECES_MOST ) ) );
		out.radius = stock::max ( what.radius, BODIES_SMALLEST );
		out.mass = stock::max ( what.mass, BODIES_SMALLEST );
		out.friction = what.friction;
		out.bend = stock::max ( what.bend, 0.0f );
		out.damping = stock::max ( what.damping, 0.0f );
		out.strength = what.strength;
		out.cut_at = what.cut_at;
		out.layer = what.layer;
		out.collide = what.collide;

	};

	if ( flat ) {

		lathe::rope_2d what;

		stock::bytes_copy ( &what, world::world_read ( in, one, in.types.rope_2d ), sizeof ( what ) );
		take ( what );
		out.from_at = { what.start.x, what.start.y, 0.0f };
		out.to_at = { what.end.x, what.end.y, 0.0f };

		return;

	}

	lathe::rope_3d what;

	stock::bytes_copy ( &what, world::world_read ( in, one, in.types.rope_3d ), sizeof ( what ) );
	take ( what );
	out.from_at = { what.start.x, what.start.y, what.start.z };
	out.to_at = { what.end.x, what.end.y, what.end.z };
	out.along = world::cells_link ( in, what.along );

}

uint64_t play::strands_hash ( const strand_settings& how ) {

	const float values [ 7 ] = { how.length, how.radius, how.mass, how.friction, how.bend, how.damping, how.strength };
	const uint32_t facts [ 5 ] = { how.to.index, how.to.generation, static_cast < uint32_t > ( how.pieces ), how.layer, how.collide ? 1u : 0u };

	return stock::hash_bytes ( facts, sizeof ( facts ), stock::hash_bytes ( values, sizeof ( values ) ) );

}

stock::vector3 play::strands_end ( const world::world& in, world::entity within, world::entity one, bool flat, stock::vector3 block, stock::vector3 at ) {

	world::placed_transform placed = enclosing_seen ( in, within, one );
	stock::vector3 made = stock::relative ( placed.position, stock::precise ( block ) ) + stock::rotate ( stock::normalize ( placed.rotation ), at * placed.scale );

	if ( flat )
		made.z = 0.0f;

	return made;

}

void play::strands_lay ( stock::vector3 from, stock::vector3 to, float length, int32_t count, strand& out ) {

	stock::vector3 across = to - from;
	float apart = stock::length ( across );
	stock::vector3 level = { across.x, 0.0f, across.z };
	stock::vector3 along = apart > BODIES_SMALLEST ? across / apart : stock::vector3 { 1.0f, 0.0f, 0.0f };
	stock::vector3 side = stock::length ( level ) > BODIES_SMALLEST ? stock::normalize ( level ) : stock::vector3 { 1.0f, 0.0f, 0.0f };
	stock::vector3 normal = stock::cross ( side, { 0.0f, 1.0f, 0.0f } );
	stock::vector3 down = stock::cross ( along, normal );
	float piece = length / static_cast < float > ( count );
	float low = 0.0f;
	float high = 2.0f * stock::pi_float / static_cast < float > ( count );

	if ( down.y > 0.0f )
		down = -down;

	for ( int32_t i = 0; i < STRANDS_HALVINGS && apart < length; i++ ) {

		float turn = ( low + high ) * 0.5f;
		float reach = piece * stock::sin ( turn * 0.5f * static_cast < float > ( count ) ) / stock::sin ( turn * 0.5f );

		if ( reach > apart )
			low = turn;
		else
			high = turn;

	}

	float far = apart < length ? piece : apart / static_cast < float > ( count );
	stock::vector3 at = from;

	out.pieces.clear ( );
	out.head.count = count;
	out.head.length = length;

	for ( int32_t i = 0; i < count; i++ ) {

		float angle = low * ( static_cast < float > ( count - 1 ) * 0.5f - static_cast < float > ( i ) );
		stock::vector3 way = along * stock::cos ( angle ) + down * stock::sin ( angle );
		strand_piece& made = out.pieces.emplace ( );

		made.position = at + way * ( far * 0.5f );
		made.rotation = stock::rotation_between ( { 0.0f, 1.0f, 0.0f }, way );
		made.before = made.position;
		made.turned_before = made.rotation;
		at = at + way * far;

	}

}

bool play::strands_path ( const world::world& in, world::entity within, world::entity along, stock::vector3 block, stock::list < stock::vector3 >& out ) {

	lathe::path_3d path;

	if ( !world::entities_alive ( in.entities, along ) || !world::cells_read ( in, along, in.types.path_3d, path ) || lathe::path_parts ( path ) < 1 )
		return false;

	int32_t steps = path.smooth ? STRANDS_PATH_FINE : 1;

	for ( int32_t part = 0; part < lathe::path_parts ( path ); part++ ) {

		for ( int32_t i = part == 0 ? 0 : 1; i <= steps; i++ ) {

			lathe::vector3 spot = lathe::path_spot ( path, part, static_cast < float > ( i ) / static_cast < float > ( steps ) );

			out.push ( strands_end ( in, within, along, false, block, { spot.x, spot.y, spot.z } ) );

		}

	}

	return true;

}

bool play::strands_walk ( const stock::list < stock::vector3 >& line, float piece, int32_t count, strand* out ) {

	stock::vector3 at = line [ 0 ];
	stock::vector3 way = { 1.0f, 0.0f, 0.0f };
	int32_t next = 1;
	bool inside = true;

	for ( int32_t i = 0; i < count; i++ ) {

		while ( next < line.count ( ) && stock::length ( line [ next ] - at ) < piece )
			next++;

		stock::vector3 to = at + way * piece;

		if ( next < line.count ( ) ) {

			stock::vector3 from = line [ next - 1 ];
			stock::vector3 side = line [ next ] - from;
			stock::vector3 apart = from - at;
			float a = stock::dot ( side, side );
			float b = stock::dot ( apart, side );
			float c = stock::dot ( apart, apart ) - piece * piece;
			float share = ( stock::sqrt ( stock::max ( b * b - a * c, 0.0f ) ) - b ) / stock::max ( a, 0.0000001f );

			to = from + side * stock::saturate ( share );

		} else {

			stock::vector3 left = line.back ( ) - at;

			if ( inside && stock::length ( left ) > BODIES_SMALLEST )
				to = at + stock::normalize ( left ) * piece;

			inside = false;

		}

		if ( stock::length ( to - at ) > BODIES_SMALLEST )
			way = stock::normalize ( to - at );

		if ( out ) {

			strand_piece& made = out->pieces.emplace ( );

			made.position = at + way * ( piece * 0.5f );
			made.rotation = stock::rotation_between ( { 0.0f, 1.0f, 0.0f }, way );
			made.before = made.position;
			made.turned_before = made.rotation;

		} else if ( !inside ) {

			return false;

		}

		at = at + way * piece;

	}

	return inside;

}

void play::strands_follow ( const stock::list < stock::vector3 >& line, float length, int32_t count, strand& out ) {

	float piece = length / static_cast < float > ( count );

	if ( !( length > 0.0f ) ) {

		float low = 0.0f;
		float high = 0.0f;

		for ( int32_t i = 1; i < line.count ( ); i++ )
			high += stock::length ( line [ i ] - line [ i - 1 ] );

		high = high / static_cast < float > ( count ) * 1.001f;

		for ( int32_t i = 0; i < STRANDS_HALVINGS; i++ ) {

			float middle = ( low + high ) * 0.5f;

			if ( strands_walk ( line, middle, count, nullptr ) )
				low = middle;
			else
				high = middle;

		}

		piece = stock::max ( low, BODIES_SMALLEST );

	}

	out.pieces.clear ( );
	out.head.count = count;
	out.head.length = piece * static_cast < float > ( count );
	strands_walk ( line, piece, count, &out );

}

void play::strands_start ( const world::world& in, world::entity one, bool flat, const strand_settings& how, strand& out ) {

	bool held = world::entities_alive ( in.entities, how.to );
	world::entity within = enclosing_of ( in, one );
	stock::vector3 block = physics::frames_block ( enclosing_seen ( in, within, one ).position );
	stock::vector3 from = strands_end ( in, within, one, flat, block, how.from_at );
	float length = how.length;

	if ( !held && !( length > 0.0f ) )
		length = STRANDS_FREE_LENGTH;

	stock::vector3 to = held ? strands_end ( in, within, how.to, flat, block, how.to_at ) : from - stock::vector3 { 0.0f, length, 0.0f };

	stock::list < stock::vector3 > line;

	line.push ( from );

	if ( !flat && strands_path ( in, within, how.along, block, line ) ) {

		if ( held )
			line.push ( to );
		else
			to = line.back ( );

		strands_follow ( line, how.length, how.pieces, out );

	} else {

		if ( !( length > 0.0f ) )
			length = stock::max ( stock::length ( to - from ), BODIES_SMALLEST );

		strands_lay ( from, to, length, how.pieces, out );

	}

	out.head.key = bodies_key ( one );
	out.head.block = block;
	out.head.ends [ 0 ] = from;
	out.head.ends [ 1 ] = to;

}

void play::strands_read ( const world::world& in, bool flat, stock::list < strand >& out ) {

	static_assert ( sizeof ( strand_head ) == STRANDS_HEAD_BYTES && sizeof ( strand_piece ) == STRANDS_PIECE_BYTES, "a saved rope has no padding" );

	int32_t size = 0;
	const uint8_t* bytes = bodies_saved ( in, flat ? BODIES_ROPES_2D : BODIES_ROPES_3D, size );

	out.clear ( );

	for ( int32_t at = 0; at + STRANDS_HEAD_BYTES <= size; ) {

		strand& made = out.emplace ( );

		stock::bytes_copy ( &made.head, bytes + at, STRANDS_HEAD_BYTES );
		at += STRANDS_HEAD_BYTES;

		if ( made.head.count < 1 || made.head.count > STRANDS_PIECES_MOST || at + made.head.count * STRANDS_PIECE_BYTES > size ) {

			out.pop ( );

			return;

		}

		made.pieces.resize ( made.head.count );
		stock::bytes_copy ( made.pieces.data ( ), bytes + at, made.head.count * STRANDS_PIECE_BYTES );
		at += made.head.count * STRANDS_PIECE_BYTES;

	}

}

void play::strands_shown ( const world::world& in, world::entity one, bool flat, const stock::list < strand >& all, stock::list < strand_spot >& out ) {

	int32_t at = stock::count_below ( all, [ & ] ( const strand& kept ) {

		return kept.head.key < bodies_key ( one );

	} );

	if ( at < all.count ( ) && all [ at ].head.key == bodies_key ( one ) ) {

		strands_spots ( all [ at ], in.smooth ? in.smooth->blend : 1.0f, out );
		strands_outside ( in, one, out );

		return;

	}

	strand_settings how;
	strand made;

	strands_settings ( in, one, flat, how );
	strands_start ( in, one, flat, how, made );
	strands_spots ( made, 1.0f, out );
	strands_outside ( in, one, out );

}

void play::strands_outside ( const world::world& in, world::entity one, stock::list < strand_spot >& out ) {

	world::entity within = enclosing_of ( in, one );

	for ( strand_spot& spot : out )
		spot.point = enclosing_point ( in, within, spot.point );

}

void play::strands_save ( world::world& in, bool flat, const stock::list < strand >& from ) {

	stock::list < uint8_t > bytes;

	for ( const strand& one : from ) {

		bytes.add ( reinterpret_cast < const uint8_t* > ( &one.head ), STRANDS_HEAD_BYTES );
		bytes.add ( reinterpret_cast < const uint8_t* > ( one.pieces.data ( ) ), one.head.count * STRANDS_PIECE_BYTES );

	}

	bodies_save ( in, flat ? BODIES_ROPES_2D : BODIES_ROPES_3D, bytes );

}

stock::vector3 play::strands_half ( const strand& of ) {

	return { 0.0f, of.head.length * 0.5f / static_cast < float > ( of.head.count ), 0.0f };

}

void play::strands_spots ( const strand& of, float blend, stock::list < strand_spot >& out ) {

	stock::vector3 half = strands_half ( of );

	out.clear ( );

	auto ends = [ & ] ( const strand_piece& one, float side ) {

		stock::vector3 now = one.position + stock::rotate ( one.rotation, half * side );
		stock::vector3 before = one.before + stock::rotate ( one.turned_before, half * side );

		return physics::frames_whole ( stock::lerp ( before, now, blend ), of.head.block );

	};

	for ( int32_t i = 0; i < of.pieces.count ( ); i++ ) {

		const strand_piece& one = of.pieces [ i ];

		if ( i == 0 || ( one.flags & STRANDS_CUT ) )
			out.push ( { ends ( one, -1.0f ), true } );
		else
			out.back ( ).point = ( out.back ( ).point + ends ( one, -1.0f ) ) * 0.5f;

		out.push ( { ends ( one, 1.0f ) } );

	}

}