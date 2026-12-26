#include "graphics/baked/baking/baking.h"
#include "graphics/baked/dotting/dotting.h"
#include "jobs/loops/loops.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool graphics::baking_make ( bake_order& order, jobs::pool& on, baked_light& out, stock::text& why ) {

	baking work;
	bake_rows rows;
	stock::matrix4 lens;

	out = { };
	work.order = &order;
	work.out = &out;
	work.scene.root = order.root;
	scenes_begin ( work.scene, order.light, &lens.columns [ 0 ].x );
	paths_strengths ( work.strengths );
	baking_lamps ( work );

	for ( int32_t i = 0; i < order.sources.count ( ); i++ )
		baking_add ( work, i );

	if ( work.placed.empty ( ) ) {

		why = "Nothing in the scene can hold baked light";

		return false;

	}

	if ( !baking_lay ( work ) ) {

		why = "The scene is too large for the light it may keep";

		return false;

	}

	stock::rays_build ( work.scene.points, work.scene.triangles, work.scene.tree );
	dotting_lay ( work );

	int64_t total = out.height;

	for ( const baked_grid& one : out.grids )
		total += one.count [ 1 ] * static_cast < int64_t > ( one.count [ 2 ] );

	order.total.store ( total );
	rows.work = &work;
	jobs::parallel_for ( on, out.height, 1, rows );
	dotting_make ( work, on );

	if ( order.stopping.load ( ) != 0 ) {

		why = "Stopped";

		return false;

	}

	baking_fill ( work );
	out.texels.resize ( work.texels.count ( ) );

	if ( order.smooth ) {

		baking_even ( work, on );

		return true;

	}

	for ( int32_t i = 0; i < work.texels.count ( ); i++ )
		out.texels [ i ] = work.texels [ i ].light;

	return true;

}

void graphics::baking_add ( baking& work, int32_t source ) {

	const mesh_item& item = work.order->sources [ source ].item;
	int32_t first = work.scene.triangles.count ( );
	bake_placed made;

	scenes_item ( work.scene, item );

	int32_t count = work.scene.triangles.count ( ) - first;

	if ( count == 0 || item.blend != MESH_BLEND_OPAQUE )
		return;

	made.shape = baking_shape ( work, item );

	if ( made.shape == BAKING_NONE || work.layouts [ made.shape ].parts.piece_of.count ( ) != count )
		return;

	made.source = source;
	made.first = first;
	stock::bytes_copy ( &made.place, item.model, sizeof ( made.place ) );
	work.placed.push ( made );

}

int32_t graphics::baking_shape ( baking& work, const mesh_item& item ) {

	stock::list < baked_shape >& shapes = work.out->shapes;

	for ( int32_t i = 0; i < shapes.count ( ); i++ )
		if ( shapes [ i ].file == item.file && ( !item.file.empty ( ) || shapes [ i ].shape == item.shape ) )
			return work.layouts [ i ].failed ? BAKING_NONE : i;

	baked_shape made;
	bake_layout layout;

	made.file = item.file;
	made.shape = item.shape;
	baking_corners ( work, item, made, layout.corners );
	layout.failed = !models::unfolding_make ( UNFOLDING_TURN, layout.corners, layout.parts );

	if ( !layout.failed )
		models::unfolding_split ( layout.parts, made.indices, made.vertices, made.added );

	int32_t at = layout.failed ? BAKING_NONE : shapes.count ( );

	shapes.push ( stock::move ( made ) );
	work.layouts.push ( stock::move ( layout ) );

	return at;

}

void graphics::baking_corners ( baking& work, const mesh_item& item, baked_shape& shape, stock::list < stock::vector3 >& corners ) {

	if ( item.file.empty ( ) ) {

		const solid_range& range = work.scene.solids.ranges [ 0 ] [ static_cast < int32_t > ( item.shape ) ];

		shape.base = work.scene.solids.points.count ( );

		for ( int32_t i = 0; i < range.index_count; i++ )
			shape.base = stock::min ( shape.base, static_cast < int32_t > ( work.scene.solids.indices [ range.first_index + i ] ) );

		for ( int32_t i = 0; i < range.index_count; i++ ) {

			int32_t at = static_cast < int32_t > ( work.scene.solids.indices [ range.first_index + i ] );
			stock::vector3 place;

			stock::bytes_copy ( &place, work.scene.solids.points [ at ].position, 12 );
			shape.indices.push ( static_cast < uint32_t > ( at - shape.base ) );
			shape.vertices = stock::max ( shape.vertices, at - shape.base + 1 );
			corners.push ( place );

		}

		return;

	}

	const models::model& data = scenes_model ( work.scene, item.file ).data;
	stock::list < stock::matrix4 > deltas;

	if ( !data.binds.empty ( ) || !data.morphs.empty ( ) )
		return;

	shape.vertices = data.vertices.count ( );
	models::model_pose ( data.nodes, nullptr, 0.0f, deltas );

	for ( const models::model_part& part : data.parts ) {

		for ( int32_t i = 0; i < part.index_count; i++ ) {

			uint32_t at = data.indices [ part.first_index + i ];
			stock::vector3 place;

			stock::bytes_copy ( &place, data.vertices [ static_cast < int32_t > ( at ) ].position, 12 );
			shape.indices.push ( at );
			corners.push ( part.node >= 0 && part.node < deltas.count ( ) ? stock::transform_point ( deltas [ part.node ], place ) : place );

		}

	}

}

bool graphics::baking_lay ( baking& work ) {

	baked_light& out = *work.out;
	stock::list < models::pack_page > pages;
	float fine = work.order->fine;
	int64_t most = work.order->most;
	int32_t allowed = static_cast < int32_t > ( stock::clamp < int64_t > ( stock::min < int64_t > ( work.order->pages, BAKING_TEXELS_MOST / stock::max < int64_t > ( most * most, 1 ) ), 1, BAKING_PAGES_MOST ) );

	for ( int32_t i = 0; i < BAKING_TRIES; i++, fine *= BAKING_SHRINK ) {

		work.rects.clear ( );
		work.steps.clear ( );

		for ( bake_placed& one : work.placed ) {

			float own = fine * work.order->sources [ one.source ].finer;

			one.rects = work.rects.count ( );

			for ( const models::unfold_piece& piece : work.layouts [ one.shape ].parts.pieces ) {

				models::pack_rect rect;

				models::unfolding_rect ( piece, models::unfolding_wide ( piece, one.place ) * own, rect );
				work.rects.push ( rect );
				work.steps.push ( 1.0f / own );

			}

		}

		if ( !models::packing_lay ( work.rects, BAKING_GAP, work.order->most, pages ) || pages.empty ( ) || pages.count ( ) > allowed )
			continue;

		int32_t high = 0;

		out.width = 0;

		for ( const models::pack_page& page : pages ) {

			out.width = stock::max ( out.width, page.width );
			high = stock::max ( high, page.height );

		}

		for ( models::pack_rect& rect : work.rects )
			rect.y += rect.page * high;

		out.pages = pages.count ( );
		out.height = high * out.pages;
		out.fine = fine;
		work.texels.resize ( out.width * out.height );

		for ( const bake_placed& one : work.placed )
			baking_place ( work, one );

		return true;

	}

	return false;

}

void graphics::baking_place ( baking& work, const bake_placed& one ) {

	baked_light& out = *work.out;
	const bake_layout& layout = work.layouts [ one.shape ];
	const baked_shape& shape = out.shapes [ one.shape ];
	baked_item made;

	made.key = work.order->sources [ one.source ].key;
	made.shape = one.shape;
	made.first = out.corners.count ( );
	out.items.push ( made );
	out.corners.resize ( made.first + shape.vertices + shape.added.count ( ) );
	out.leaves.resize ( out.corners.count ( ) );

	for ( int32_t i = made.first; i < out.corners.count ( ); i++ ) {

		out.corners [ i ] = 0;
		out.leaves [ i ] = 0;

	}

	int32_t high = out.height / out.pages;

	for ( int32_t i = 0; i < layout.parts.piece_of.count ( ); i++ ) {

		stock::vector2 corners [ 3 ];
		int32_t number = layout.parts.piece_of [ i ];

		if ( number == UNFOLDING_NONE )
			continue;

		const models::unfold_piece& piece = layout.parts.pieces [ number ];
		stock::vector2 fine = models::unfolding_wide ( piece, one.place ) * out.fine;

		for ( int32_t k = 0; k < 3; k++ ) {

			corners [ k ] = models::unfolding_corner ( piece, work.rects [ one.rects + number ], fine, layout.corners [ i * 3 + k ] );

			uint32_t x = static_cast < uint32_t > ( corners [ k ].x / out.width * BAKING_WHOLE + 0.5f );
			int32_t page = work.rects [ one.rects + number ].page;
			uint32_t y = static_cast < uint32_t > ( ( corners [ k ].y - static_cast < float > ( page * high ) ) / high * BAKING_WHOLE + 0.5f );
			int32_t point = made.first + static_cast < int32_t > ( shape.indices [ i * 3 + k ] );

			out.corners [ point ] = x | y << 16;
			out.leaves [ point ] = static_cast < uint8_t > ( page );

		}

		baking_cover ( work, one.first + i, one.rects + number, corners );

	}

}

void graphics::baking_cover ( baking& work, int32_t triangle, int32_t piece, const stock::vector2* corners ) {

	const models::pack_rect& rect = work.rects [ piece ];
	int32_t wide = rect.turned ? rect.height : rect.width;
	int32_t high = rect.turned ? rect.width : rect.height;
	int32_t left = static_cast < int32_t > ( stock::floor ( stock::min ( corners [ 0 ].x, stock::min ( corners [ 1 ].x, corners [ 2 ].x ) ) - BAKING_REACH ) );
	int32_t right = static_cast < int32_t > ( stock::ceil ( stock::max ( corners [ 0 ].x, stock::max ( corners [ 1 ].x, corners [ 2 ].x ) ) + BAKING_REACH ) );
	int32_t top = static_cast < int32_t > ( stock::floor ( stock::min ( corners [ 0 ].y, stock::min ( corners [ 1 ].y, corners [ 2 ].y ) ) - BAKING_REACH ) );
	int32_t bottom = static_cast < int32_t > ( stock::ceil ( stock::max ( corners [ 0 ].y, stock::max ( corners [ 1 ].y, corners [ 2 ].y ) ) + BAKING_REACH ) );

	for ( int32_t y = stock::max ( top, rect.y ); y < stock::min ( bottom, rect.y + high ); y++ ) {

		for ( int32_t x = stock::max ( left, rect.x ); x < stock::min ( right, rect.x + wide ); x++ ) {

			bake_texel& one = work.texels [ y * work.out->width + x ];
			float u = 0.0f;
			float v = 0.0f;
			float off = baking_nearest ( corners, { x + 0.5f, y + 0.5f }, u, v );

			if ( off >= one.off )
				continue;

			one.triangle = triangle;
			one.piece = piece;
			one.off = off;
			one.u = u;
			one.v = v;

		}

	}

}

float graphics::baking_nearest ( const stock::vector2* corners, stock::vector2 at, float& u, float& v ) {

	stock::vector2 one = corners [ 1 ] - corners [ 0 ];
	stock::vector2 two = corners [ 2 ] - corners [ 0 ];
	stock::vector2 way = at - corners [ 0 ];
	float whole = stock::cross ( one, two );
	float best = BAKING_REACH * 2.0f;

	if ( whole > 0.0f ) {

		u = stock::cross ( way, two ) / whole;
		v = stock::cross ( one, way ) / whole;

		if ( u >= 0.0f && v >= 0.0f && u + v <= 1.0f )
			return 0.0f;

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::vector2 side = corners [ ( i + 1 ) % 3 ] - corners [ i ];
		float along = stock::clamp ( stock::dot ( at - corners [ i ], side ) / stock::max ( stock::length_squared ( side ), 0.000001f ), 0.0f, 1.0f );
		float off = stock::length ( corners [ i ] + side * along - at );

		if ( off >= best )
			continue;

		best = off;
		u = i == 0 ? along : i == 1 ? 1.0f - along : 0.0f;
		v = i == 1 ? along : i == 2 ? 1.0f - along : 0.0f;

	}

	return best;

}

void graphics::baking_spot ( const baking& work, const bake_texel& texel, path_place& out ) {

	const still_scene& scene = work.scene;
	const stock::ray_triangle& one = scene.triangles [ texel.triangle ];
	const stock::vector3 corners [ 3 ] = { scene.points [ one.corners [ 0 ] ], scene.points [ one.corners [ 1 ] ], scene.points [ one.corners [ 2 ] ] };
	float rest = 1.0f - texel.u - texel.v;
	stock::vector3 at = corners [ 0 ] * rest + corners [ 1 ] * texel.u + corners [ 2 ] * texel.v;
	stock::vector3 inward = ( corners [ 0 ] + corners [ 1 ] + corners [ 2 ] ) / 3.0f - at;

	at = at + inward * stock::min ( BAKING_INSIDE / stock::max ( stock::length ( inward ) * work.out->fine, 0.000001f ), BAKING_INSIDE_MOST );

	out.normal = stock::normalize ( scene.normals [ one.corners [ 0 ] ] * rest + scene.normals [ one.corners [ 1 ] ] * texel.u + scene.normals [ one.corners [ 2 ] ] * texel.v );
	out.faces = stock::normalize ( stock::cross ( corners [ 1 ] - corners [ 0 ], corners [ 2 ] - corners [ 0 ] ) );

	if ( stock::dot ( out.faces, out.normal ) < 0.0f )
		out.faces = -out.faces;

	out.at = at + out.faces * ( PATHS_NUDGE * ( 1.0f + stock::max ( stock::abs ( at.x ), stock::max ( stock::abs ( at.y ), stock::abs ( at.z ) ) ) ) );

}

stock::vector3 graphics::baking_around ( stock::vector3 normal, stock::vector3 faces, stock::random_state& random ) {

	stock::vector3 x;
	stock::vector3 y;
	float turn = stock::random_unit ( random ) * 2.0f * stock::pi_float;
	float wide = stock::random_unit ( random );

	paths_across ( normal, x, y );

	stock::vector3 way = stock::normalize ( ( x * stock::cos ( turn ) + y * stock::sin ( turn ) ) * stock::sqrt ( wide ) + normal * stock::sqrt ( stock::max ( 1.0f - wide, 0.0f ) ) );
	float under = stock::dot ( way, faces );

	return under < 0.0f ? way - faces * ( 2.0f * under ) : way;

}

void graphics::baking_gather ( const baking& work, int64_t number, bake_texel& texel ) {

	const bake_order& order = *work.order;
	path_settings how;
	path_rows rows;
	path_place spot;
	stock::random_state random = stock::random_seeded ( order.seed, static_cast < uint64_t > ( number ) );
	stock::vector3 sum;
	double squares = 0.0;
	int32_t behind = 0;

	baking_spot ( work, texel, spot );

	for ( int32_t i = 0; i < BAKING_PROBES; i++ ) {

		path_place met;

		behind += paths_meet ( work.scene, work.strengths, spot.at, baking_around ( spot.normal, spot.faces, random ), random, met ) && met.inside ? 1 : 0;

	}

	texel.behind = behind > BAKING_PROBES * BAKING_BEHIND;

	if ( texel.behind )
		return;

	how.bounces = stock::max ( order.bounces - 1, 0 );
	rows.scene = &work.scene;
	rows.how = &how;
	rows.strengths = work.strengths;
	rows.matte = true;

	for ( int32_t i = 0; i < order.samples; i++ ) {

		stock::vector3 one = paths_follow ( rows, spot.at, baking_around ( spot.normal, spot.faces, random ), random );
		float most = paths_most ( one );

		sum = sum + one;
		squares += static_cast < double > ( most ) * static_cast < double > ( most );

	}

	float count = static_cast < float > ( stock::max ( order.samples, 1 ) );
	float middle = paths_most ( sum / count );

	texel.light = sum / count;
	texel.unsure = stock::max ( static_cast < float > ( squares / static_cast < double > ( count ) ) - middle * middle, 0.0f ) / count;

	for ( int32_t i : work.lamps )
		baking_lamp ( work, order.light.lamps [ i ], spot, random, texel );

}

void graphics::baking_lamps ( baking& work ) {

	const stock::list < mesh_lamp >& lamps = work.order->light.lamps;

	for ( int32_t i = 0; i < lamps.count ( ); i++ ) {

		const mesh_lamp& one = lamps [ i ];

		if ( !one.baked || paths_most ( { one.color [ 0 ], one.color [ 1 ], one.color [ 2 ] } ) <= 0.0f )
			continue;

		work.lamps.push ( i );
		work.out->lamps.push ( one.baked );

	}

}

stock::vector3 graphics::baking_aside ( const baking& work, const path_place& spot, float step, stock::random_state& random ) {

	stock::vector3 x;
	stock::vector3 y;
	path_light way;

	paths_across ( spot.faces, x, y );

	stock::vector3 off = ( x * ( stock::random_unit ( random ) - 0.5f ) + y * ( stock::random_unit ( random ) - 0.5f ) ) * step;

	way.away = stock::length ( off );
	way.casters = MESH_LAYERS_ALL;

	if ( way.away <= PATHS_NUDGE )
		return spot.at;

	way.toward = off / way.away;

	return paths_open ( work.scene, spot, way, random ) ? spot.at + off : spot.at;

}

void graphics::baking_lamp ( const baking& work, const mesh_lamp& lamp, const path_place& spot, stock::random_state& random, bake_texel& texel ) {

	const still_surface& surface = work.scene.surfaces [ work.scene.triangles [ texel.triangle ].surface ];
	stock::vector3 middle = { lamp.position [ 0 ], lamp.position [ 1 ], lamp.position [ 2 ] };
	int32_t rays = stock::clamp ( work.order->samples, 1, BAKING_LAMP_RAYS );
	stock::vector3 sum;
	double squares = 0.0;

	if ( ( surface.layers & lamp.layers ) == 0 || stock::length ( middle - spot.at ) >= lamp.range + work.steps [ texel.piece ] )
		return;

	for ( int32_t i = 0; i < rays; i++ ) {

		path_place from = spot;
		path_light one;

		from.at = baking_aside ( work, spot, work.steps [ texel.piece ], random );

		if ( !paths_lamp_point ( lamp, from.at, random, one ) )
			continue;

		float facing = stock::dot ( spot.normal, one.toward );

		if ( facing <= 0.0f || stock::dot ( spot.faces, one.toward ) <= 0.0f || !paths_open ( work.scene, from, one, random ) )
			continue;

		stock::vector3 lit = one.color * facing;
		float most = paths_most ( lit );

		sum = sum + lit;
		squares += static_cast < double > ( most ) * static_cast < double > ( most );

	}

	float count = static_cast < float > ( rays );
	float even = paths_most ( sum / count );

	texel.light = texel.light + sum / count;
	texel.unsure += stock::max ( static_cast < float > ( squares / static_cast < double > ( count ) ) - even * even, 0.0f ) / count;

}

void graphics::bake_rows::operator ( ) ( const jobs::piece& part ) const {

	int32_t width = work->out->width;

	for ( int64_t y = part.begin; y < part.end; y++ ) {

		for ( int64_t at = y * width; at < ( y + 1 ) * width; at++ ) {

			bake_texel& one = work->texels [ static_cast < int32_t > ( at ) ];

			if ( work->order->stopping.load ( ) != 0 )
				return;

			if ( one.triangle != BAKING_NONE )
				baking_gather ( *work, at, one );

		}

		work->order->done.add ( 1 );

	}

}

void graphics::baking_fill ( baking& work ) {

	int32_t width = work.out->width;
	int32_t height = work.out->height;
	stock::list < bake_texel > before;

	for ( int32_t i = 0; i < BAKING_FILLS; i++ ) {

		before = work.texels;

		for ( int32_t at = 0; at < before.count ( ); at++ ) {

			stock::vector3 sum;
			float unsure = 0.0f;
			float count = 0.0f;

			if ( before [ at ].piece == BAKING_NONE || !before [ at ].behind )
				continue;

			for ( int32_t k = 0; k < 9; k++ ) {

				int32_t x = at % width + k % 3 - 1;
				int32_t y = at / width + k / 3 - 1;

				if ( x < 0 || y < 0 || x >= width || y >= height )
					continue;

				const bake_texel& near = before [ y * width + x ];

				if ( near.piece != before [ at ].piece || near.behind )
					continue;

				sum = sum + near.light;
				unsure += near.unsure;
				count += 1.0f;

			}

			if ( count == 0.0f )
				continue;

			work.texels [ at ].light = sum / count;
			work.texels [ at ].unsure = unsure / count;
			work.texels [ at ].behind = false;

		}

	}

}

void graphics::bake_smooth::operator ( ) ( const jobs::piece& part ) const {

	const float weights [ BAKING_SPREAD + 1 ] = { 0.375f, 0.25f, 0.0625f };
	int32_t width = work->out->width;
	int32_t height = work->out->height;

	for ( int64_t row = part.begin; row < part.end; row++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			int32_t y = static_cast < int32_t > ( row );
			int32_t place = y * width + x;
			int32_t piece = work->texels [ place ].piece;
			const bake_shade& here = ( *from ) [ place ];
			float bright = paths_most ( here.light );
			stock::vector3 sum;
			float total = 0.0f;
			float unsure = 0.0f;

			if ( piece == BAKING_NONE )
				continue;

			float own = baking_unsure ( *work, *from, x, y );

			for ( int32_t k = 0; k < ( BAKING_SPREAD * 2 + 1 ) * ( BAKING_SPREAD * 2 + 1 ); k++ ) {

				int32_t right = k % ( BAKING_SPREAD * 2 + 1 ) - BAKING_SPREAD;
				int32_t under = k / ( BAKING_SPREAD * 2 + 1 ) - BAKING_SPREAD;
				int32_t across = x + right * apart;
				int32_t down = y + under * apart;

				if ( across < 0 || down < 0 || across >= width || down >= height || work->texels [ down * width + across ].piece != piece )
					continue;

				const bake_shade& near = ( *from ) [ down * width + across ];
				float off = paths_most ( near.light ) - bright;
				float both = own + near.unsure;
				float share = weights [ stock::abs ( right ) ] * weights [ stock::abs ( under ) ] * stock::exp ( -off * off / stock::max ( both * BAKING_DOUBT, 0.0000001f ) );

				sum = sum + near.light * share;
				unsure += near.unsure * share * share;
				total += share;

			}

			bake_shade& made = ( *into ) [ place ];

			made.light = total > 0.0f ? sum / total : here.light;
			made.unsure = total > 0.0f ? unsure / ( total * total ) : here.unsure;

		}

	}

}

float graphics::baking_unsure ( const baking& work, const stock::list < bake_shade >& from, int32_t x, int32_t y ) {

	int32_t width = work.out->width;
	int32_t piece = work.texels [ y * width + x ].piece;
	float sum = 0.0f;
	float count = 0.0f;

	for ( int32_t k = 0; k < 9; k++ ) {

		int32_t across = x + k % 3 - 1;
		int32_t down = y + k / 3 - 1;

		if ( across < 0 || down < 0 || across >= width || down >= work.out->height || work.texels [ down * width + across ].piece != piece )
			continue;

		sum += from [ down * width + across ].unsure;
		count += 1.0f;

	}

	return count > 0.0f ? sum / count : 0.0f;

}

void graphics::baking_even ( const baking& work, jobs::pool& on ) {

	stock::list < bake_shade > shades [ 2 ];
	bake_smooth even;

	for ( stock::list < bake_shade >& one : shades )
		one.resize ( work.texels.count ( ) );

	for ( int32_t i = 0; i < work.texels.count ( ); i++ ) {

		shades [ 0 ] [ i ].light = work.texels [ i ].light;
		shades [ 0 ] [ i ].unsure = work.texels [ i ].unsure;

	}

	for ( int32_t i = 0; i < BAKING_PASSES; i++ ) {

		even.work = &work;
		even.from = &shades [ i % 2 ];
		even.into = &shades [ ( i + 1 ) % 2 ];
		even.apart = 1 << i;
		jobs::parallel_for ( on, work.out->height, 1, even );

	}

	for ( int32_t i = 0; i < work.texels.count ( ); i++ )
		work.out->texels [ i ] = shades [ BAKING_PASSES % 2 ] [ i ].light;

}