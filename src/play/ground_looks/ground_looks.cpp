#include "play/ground_looks/ground_looks.h"
#include "play/drawing/drawing.h"
#include "play/framing/framing.h"
#include "sdk/lathe/lathe.h"
#include "world/cells/cells.h"
#include "world/queries/queries.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/transforms/transforms.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

constinit play::ground_looks_hold play::ground_looks_now;

void play::ground_looks_close ( ) {

	stock::spin_hold held ( ground_looks_now.guard );

	if ( ground_looks_now.open )
		stock::destroy ( ground_looks_now.open );

	ground_looks_now.open = nullptr;

}

bool play::ground_looks_place ( const world::world& in, world::entity one, world::placed_transform& placed, stock::vector3& size, stock::shared < forming_relief >& relief ) {

	lathe::heights_3d rule;

	if ( !world::cells_read ( in, one, in.types.heights_3d, rule ) )
		return false;

	const char* picture = world::cells_text ( in, rule.picture );

	if ( !picture [ 0 ] )
		return false;

	placed = drawing_place ( in, one );
	size = stock::abs ( stock::vector3 { rule.size.x, rule.size.y, rule.size.z } * placed.scale );
	relief = forming_relief_share ( picture );

	return relief.get ( ) && relief.get ( )->problem.empty ( ) && relief.get ( )->columns > 0 && relief.get ( )->rows > 0 && size.x > 0.0f && size.z > 0.0f;

}

void play::ground_looks_gather ( world::world& in, const stock::vector3d& origin, uint32_t sees, stock::list < graphics::mesh_item >& out ) {

	world::query_walk walk;
	world::query_chunk chunk;

	if ( in.types.heights_3d < 0 )
		return;

	while ( world::query_each ( in, in.types.heights_3d, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			world::entity one = chunk.ids [ r ];
			world::placed_transform placed;
			stock::vector3 size;
			stock::shared < forming_relief > relief;
			stock::list < ground_piece > pieces;
			stock::transform shaped;
			graphics::mesh_item item;
			ground_piece whole;
			lathe::heights_3d rule;

			world::cells_read ( in, one, in.types.heights_3d, rule );

			if ( !rule.shown || !framing_shown ( in, one, sees ) || !ground_looks_place ( in, one, placed, size, relief ) )
				continue;

			while ( ( GROUND_LOOKS_SIDE << whole.level ) < stock::max ( relief.get ( )->columns, relief.get ( )->rows ) )
				whole.level++;

			item.rough = GROUND_LOOKS_ROUGH;
			drawing_material ( in, one, item );
			drawing_item_place ( in, one, origin, item );
			item.casts = rule.shadows;
			shaped.position = stock::relative ( placed.position, origin );
			shaped.rotation = placed.rotation;

			stock::matrix4 model = stock::transform_matrix ( shaped );

			stock::bytes_copy ( item.model, &model, 64 );
			ground_looks_split ( *relief.get ( ), size, stock::rotate ( stock::conjugate ( placed.rotation ), -shaped.position ), whole, pieces );

			for ( const ground_piece& piece : pieces ) {

				ground_looks_find ( *relief.get ( ), size, piece, item.sheet );

				if ( !item.sheet.get ( )->corners.empty ( ) )
					out.push ( item );

			}

		}

	}

}

void play::ground_looks_split ( const forming_relief& of, stock::vector3 size, stock::vector3 eye, ground_piece at, stock::list < ground_piece >& out ) {

	int32_t side = GROUND_LOOKS_SIDE << at.level;

	if ( at.x * side >= of.columns || at.z * side >= of.rows )
		return;

	float across = size.x / static_cast < float > ( of.columns );
	float down = size.z / static_cast < float > ( of.rows );
	float left = static_cast < float > ( at.x * side ) * across - size.x * 0.5f;
	float top = static_cast < float > ( at.z * side ) * down - size.z * 0.5f;
	float wide = static_cast < float > ( side ) * across;
	float deep = static_cast < float > ( side ) * down;
	stock::vector3 apart = { stock::max ( stock::max ( left - eye.x, eye.x - left - wide ), 0.0f ), stock::max ( stock::max ( -eye.y, eye.y - size.y ), 0.0f ), stock::max ( stock::max ( top - eye.z, eye.z - top - deep ), 0.0f ) };

	if ( at.level == 0 || stock::length ( apart ) > stock::max ( wide, deep ) * GROUND_LOOKS_NEAR ) {

		out.push ( at );

		return;

	}

	for ( int32_t i = 0; i < 4; i++ )
		ground_looks_split ( of, size, eye, { at.level - 1, at.x * 2 + i % 2, at.z * 2 + i / 2 }, out );

}

void play::ground_looks_find ( const forming_relief& of, stock::vector3 size, ground_piece at, stock::shared < graphics::mesh_sheet >& out ) {

	uint64_t mark = stock::hash_bytes ( &size, 12, of.hash );
	ground_look made;
	ground_samples samples;

	{

		stock::spin_hold held ( ground_looks_now.guard );

		if ( !ground_looks_now.open )
			ground_looks_now.open = stock::create < ground_looks_shelf > ( stock::memory_tag::RENDER );

		ground_looks_shelf& shelf = *ground_looks_now.open;

		shelf.used++;

		for ( ground_look& look : shelf.looks ) {

			if ( look.mark != mark || look.at.level != at.level || look.at.x != at.x || look.at.z != at.z )
				continue;

			look.used = shelf.used;
			out = look.sheet;

			return;

		}

	}

	ground_looks_sample ( of, at, samples );
	made.mark = mark;
	made.key = ground_looks_key ( of, size, at, samples );
	made.at = at;

	{

		stock::spin_hold held ( ground_looks_now.guard );

		for ( ground_look& look : ground_looks_now.open->looks ) {

			if ( look.key != made.key )
				continue;

			look.mark = mark;
			look.used = ground_looks_now.open->used;
			out = look.sheet;

			return;

		}

	}

	graphics::mesh_sheet sheet;

	ground_looks_make ( of, size, samples, sheet );
	made.sheet = stock::shared < graphics::mesh_sheet > ( stock::move ( sheet ), stock::memory_tag::RENDER );
	out = made.sheet;

	stock::spin_hold held ( ground_looks_now.guard );

	made.used = ground_looks_now.open->used;
	ground_looks_keep ( *ground_looks_now.open, made );

}

void play::ground_looks_sample ( const forming_relief& of, ground_piece at, ground_samples& out ) {

	int32_t step = 1 << at.level;
	int32_t side = GROUND_LOOKS_SIDE << at.level;

	auto line = [ & ] ( int32_t from, int32_t most, stock::list < int32_t >& into ) {

		int32_t end = stock::min ( from + side, most );
		int32_t count = ( end - from + step - 1 ) / step;

		for ( int32_t i = -1; i <= count + 1; i++ )
			into.push ( i > count ? stock::min ( end + step, most ) : stock::clamp ( from + i * step, 0, end ) );

		return count;

	};

	out.columns = line ( at.x * side, of.columns, out.across );
	out.rows = line ( at.z * side, of.rows, out.down );

	for ( int32_t z : out.down )
		for ( int32_t x : out.across )
			out.heights.push ( of.heights [ z * ( of.columns + 1 ) + x ] );

	for ( int32_t z = 1; !of.holes.empty ( ) && z <= out.rows; z++ )
		for ( int32_t x = 1; x <= out.columns; x++ )
			out.holes.push ( of.holes [ ( out.down [ z ] + out.down [ z + 1 ] ) / 2 * of.columns + ( out.across [ x ] + out.across [ x + 1 ] ) / 2 ] );

}

uint64_t play::ground_looks_key ( const forming_relief& of, stock::vector3 size, ground_piece at, const ground_samples& samples ) {

	const int32_t place [ 5 ] = { of.columns, of.rows, at.level, at.x, at.z };
	uint64_t key = stock::hash_bytes ( &size, 12, stock::hash_bytes ( place, sizeof ( place ) ) );

	key = stock::hash_bytes ( samples.heights.data ( ), static_cast < int64_t > ( samples.heights.count ( ) ) * 4, key );

	return stock::hash_bytes ( samples.holes.data ( ), samples.holes.count ( ), key );

}

void play::ground_looks_make ( const forming_relief& of, stock::vector3 size, const ground_samples& samples, graphics::mesh_sheet& out ) {

	int32_t wide = samples.across.count ( );
	int32_t line = samples.columns + 1;
	float across = size.x / static_cast < float > ( of.columns );
	float down = size.z / static_cast < float > ( of.rows );
	float skirt = stock::max ( across, down ) * static_cast < float > ( samples.across [ 2 ] - samples.across [ 1 ] );

	auto height = [ & ] ( int32_t x, int32_t z ) {

		return samples.heights [ z * wide + x ] * size.y;

	};

	auto point = [ & ] ( int32_t x, int32_t z, float under ) {

		float run_x = static_cast < float > ( samples.across [ x + 1 ] - samples.across [ x - 1 ] ) * across;
		float run_z = static_cast < float > ( samples.down [ z + 1 ] - samples.down [ z - 1 ] ) * down;
		const float place [ 3 ] = { static_cast < float > ( samples.across [ x ] ) * across - size.x * 0.5f, height ( x, z ) - under, static_cast < float > ( samples.down [ z ] ) * down - size.z * 0.5f };
		const float picture [ 2 ] = { static_cast < float > ( samples.across [ x ] ) / static_cast < float > ( of.columns ), static_cast < float > ( samples.down [ z ] ) / static_cast < float > ( of.rows ) };
		stock::vector3 normal = stock::normalize ( stock::vector3 { ( height ( x - 1, z ) - height ( x + 1, z ) ) / run_x, 1.0f, ( height ( x, z - 1 ) - height ( x, z + 1 ) ) / run_z } );

		graphics::sheets_point ( out, place, &normal.x, picture );

		return static_cast < uint32_t > ( out.points.count ( ) / SHEET_POINT_FLOATS - 1 );

	};

	auto face = [ & ] ( uint32_t a, uint32_t b, uint32_t c ) {

		out.corners.push ( a );
		out.corners.push ( b );
		out.corners.push ( c );

	};

	auto hole = [ & ] ( int32_t x, int32_t z ) {

		return !samples.holes.empty ( ) && samples.holes [ z * samples.columns + x ] != 0;

	};

	for ( int32_t z = 1; z <= samples.rows + 1; z++ )
		for ( int32_t x = 1; x <= line; x++ )
			point ( x, z, 0.0f );

	for ( int32_t z = 0; z < samples.rows; z++ ) {

		for ( int32_t x = 0; x < samples.columns; x++ ) {

			uint32_t near = static_cast < uint32_t > ( z * line + x );
			uint32_t far = near + static_cast < uint32_t > ( line );

			if ( hole ( x, z ) )
				continue;

			face ( near, far, far + 1 );
			face ( near, far + 1, near + 1 );

		}

	}

	auto edge = [ & ] ( int32_t from_x, int32_t from_z, int32_t to_x, int32_t to_z, int32_t cell_x, int32_t cell_z ) {

		if ( hole ( cell_x, cell_z ) )
			return;

		uint32_t low_from = point ( from_x + 1, from_z + 1, skirt );
		uint32_t low_to = point ( to_x + 1, to_z + 1, skirt );
		uint32_t from = static_cast < uint32_t > ( from_z * line + from_x );
		uint32_t to = static_cast < uint32_t > ( to_z * line + to_x );

		face ( from, to, low_to );
		face ( from, low_to, low_from );

	};

	for ( int32_t i = 0; i < samples.columns; i++ ) {

		if ( samples.down [ 1 ] > 0 )
			edge ( i, 0, i + 1, 0, i, 0 );

		if ( samples.down [ samples.rows + 1 ] < of.rows )
			edge ( i + 1, samples.rows, i, samples.rows, i, samples.rows - 1 );

	}

	for ( int32_t i = 0; i < samples.rows; i++ ) {

		if ( samples.across [ 1 ] > 0 )
			edge ( 0, i + 1, 0, i, 0, i );

		if ( samples.across [ samples.columns + 1 ] < of.columns )
			edge ( samples.columns, i, samples.columns, i + 1, samples.columns - 1, i );

	}

	graphics::sheets_seal ( out );

}

void play::ground_looks_keep ( ground_looks_shelf& into, const ground_look& made ) {

	int32_t oldest = 0;

	if ( into.looks.count ( ) < GROUND_LOOKS_MOST ) {

		into.looks.push ( made );

		return;

	}

	for ( int32_t i = 1; i < into.looks.count ( ); i++ )
		if ( into.looks [ i ].used < into.looks [ oldest ].used )
			oldest = i;

	into.looks [ oldest ] = made;

}