#include "ink/letters/letters.h"
#include "fonts/raster/atlas/atlas.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "image/resize/resize.h"
#include "ink/painting/painting.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

fonts::placement ink::letters_move ( const fonts::view& table, int64_t at, fonts::tint_paint kind ) {

	fonts::placement made;
	float half_turn = 3.14159265f;
	int64_t about = -1;

	if ( kind == fonts::tint_paint::MATRIX ) {

		int64_t from = at + table.u24 ( at + 4 );

		made.xx = table.fixed ( from );
		made.yx = table.fixed ( from + 4 );
		made.xy = table.fixed ( from + 8 );
		made.yy = table.fixed ( from + 12 );
		made.dx = table.fixed ( from + 16 );
		made.dy = table.fixed ( from + 20 );

	} else if ( kind == fonts::tint_paint::MOVE ) {

		made.dx = table.i16 ( at + 4 );
		made.dy = table.i16 ( at + 6 );

	} else if ( kind == fonts::tint_paint::SCALE || kind == fonts::tint_paint::SCALE_ABOUT ) {

		made.xx = table.f2dot14 ( at + 4 );
		made.yy = table.f2dot14 ( at + 6 );
		about = kind == fonts::tint_paint::SCALE_ABOUT ? at + 8 : -1;

	} else if ( kind == fonts::tint_paint::EVEN || kind == fonts::tint_paint::EVEN_ABOUT ) {

		made.xx = table.f2dot14 ( at + 4 );
		made.yy = made.xx;
		about = kind == fonts::tint_paint::EVEN_ABOUT ? at + 6 : -1;

	} else if ( kind == fonts::tint_paint::SPIN || kind == fonts::tint_paint::SPIN_ABOUT ) {

		float angle = table.f2dot14 ( at + 4 ) * half_turn;

		made.xx = stock::cos ( angle );
		made.yx = stock::sin ( angle );
		made.xy = -made.yx;
		made.yy = made.xx;
		about = kind == fonts::tint_paint::SPIN_ABOUT ? at + 6 : -1;

	} else if ( kind == fonts::tint_paint::LEAN || kind == fonts::tint_paint::LEAN_ABOUT ) {

		made.xy = -stock::tan ( table.f2dot14 ( at + 4 ) * half_turn );
		made.yx = stock::tan ( table.f2dot14 ( at + 6 ) * half_turn );
		about = kind == fonts::tint_paint::LEAN_ABOUT ? at + 8 : -1;

	}

	if ( about < 0 )
		return made;

	fonts::placement there;
	fonts::placement back;

	there.dx = table.i16 ( about );
	there.dy = table.i16 ( about + 2 );
	back.dx = -there.dx;
	back.dy = -there.dy;

	return placement_joined ( there, placement_joined ( made, back ) );

}

void ink::letters_stops ( letter_walk& walk, int64_t at, bool varied, paint& out ) {

	const fonts::view& table = walk.font->colr;
	int32_t count = table.u16 ( at + 1 );
	int64_t size = varied ? 10 : 6;

	out.spread = table.u8 ( at ) == 1 ? paint_spread::REPEAT : table.u8 ( at ) == 2 ? paint_spread::MIRROR : paint_spread::HOLD;

	for ( int32_t i = 0; i < count && table.holds ( at + 3 + i * size, size ); i++ ) {

		int64_t from = at + 3 + i * size;
		paint_stop one;

		one.at = table.f2dot14 ( from );
		fonts::tints_color ( *walk.font, table.u16 ( from + 2 ), walk.ink, one.color );
		one.color [ 3 ] *= stock::clamp ( table.f2dot14 ( from + 4 ), 0.0f, 1.0f );
		walk.inked = walk.inked || table.u16 ( from + 2 ) == TINTS_TEXT;

		int32_t place = out.stops.count ( );

		out.stops.push ( one );

		for ( ; place > 0 && out.stops [ place - 1 ].at > one.at; place-- )
			stock::swap ( out.stops [ place ], out.stops [ place - 1 ] );

	}

}

void ink::letters_round ( const fonts::view& table, int64_t at, paint& out ) {

	fonts::point small { static_cast < float > ( table.i16 ( at + 4 ) ), static_cast < float > ( table.i16 ( at + 6 ) ) };
	fonts::point large { static_cast < float > ( table.i16 ( at + 10 ) ), static_cast < float > ( table.i16 ( at + 12 ) ) };
	float inner = table.u16 ( at + 8 );
	float outer = table.u16 ( at + 14 );

	if ( inner > outer ) {

		stock::swap ( small, large );
		stock::swap ( inner, outer );

		for ( int32_t i = 0; i < out.stops.count ( ) / 2; i++ )
			stock::swap ( out.stops [ i ], out.stops [ out.stops.count ( ) - 1 - i ] );

		for ( paint_stop& one : out.stops )
			one.at = 1.0f - one.at;

	}

	out.from = small;
	out.to = large;
	out.radius = outer;

	if ( inner <= 0.0f )
		return;

	float share = inner / outer;

	if ( outer - inner > outer * LETTERS_EVEN ) {

		out.from.x += ( small.x - large.x ) * inner / ( outer - inner );
		out.from.y += ( small.y - large.y ) * inner / ( outer - inner );

	}

	for ( paint_stop& one : out.stops )
		one.at = share + one.at * ( 1.0f - share );

}

bool ink::letters_fill ( letter_walk& walk, int64_t at, const fonts::placement& where, int32_t depth, paint& out ) {

	const fonts::view& table = walk.font->colr;
	int32_t form = table.u8 ( at );
	fonts::tint_paint kind = fonts::tints_paint_kind ( form );
	bool varied = ( form & 1 ) != 0;

	if ( depth > TINTS_DEPTH_MOST )
		return false;

	if ( kind >= fonts::tint_paint::MATRIX && kind < fonts::tint_paint::MIX )
		return letters_fill ( walk, at + table.u24 ( at + 1 ), placement_joined ( where, letters_move ( table, at, kind ) ), depth + 1, out );

	if ( kind == fonts::tint_paint::FLAT ) {

		out.kind = paint_kind::FLAT;
		fonts::tints_color ( *walk.font, table.u16 ( at + 1 ), walk.ink, out.color );
		out.color [ 3 ] *= stock::clamp ( table.f2dot14 ( at + 3 ), 0.0f, 1.0f );
		walk.inked = walk.inked || table.u16 ( at + 1 ) == TINTS_TEXT;

		return true;

	}

	if ( kind != fonts::tint_paint::LINE && kind != fonts::tint_paint::ROUND && kind != fonts::tint_paint::TURN )
		return false;

	letters_stops ( walk, at + table.u24 ( at + 1 ), varied, out );

	if ( out.stops.empty ( ) || !placement_back ( where, out.back ) ) {

		out.kind = paint_kind::NONE;

		return true;

	}

	if ( kind == fonts::tint_paint::ROUND ) {

		out.kind = paint_kind::ROUND;
		letters_round ( table, at, out );

		return true;

	}

	out.from = { static_cast < float > ( table.i16 ( at + 4 ) ), static_cast < float > ( table.i16 ( at + 6 ) ) };

	if ( kind == fonts::tint_paint::TURN ) {

		out.kind = paint_kind::TURN;
		out.to = { ( table.f2dot14 ( at + 8 ) + 1.0f ) * 0.5f, ( table.f2dot14 ( at + 10 ) + 1.0f ) * 0.5f };

		return true;

	}

	float along_x = static_cast < float > ( table.i16 ( at + 8 ) ) - out.from.x;
	float along_y = static_cast < float > ( table.i16 ( at + 10 ) ) - out.from.y;
	float side_x = static_cast < float > ( table.i16 ( at + 14 ) ) - out.from.y;
	float side_y = out.from.x - static_cast < float > ( table.i16 ( at + 12 ) );
	float size = side_x * side_x + side_y * side_y;
	float share = size > 0.0f ? ( along_x * side_x + along_y * side_y ) / size : 0.0f;

	out.kind = paint_kind::LINE;
	out.to = { out.from.x + side_x * share, out.from.y + side_y * share };

	return true;

}

bool ink::letters_shape ( letter_walk& walk, uint32_t glyph, const fonts::placement& where, path& out ) {

	if ( ++walk.steps > LETTERS_ITEMS_MOST || !fonts::face_outline ( *walk.font, glyph, out.shape ) || out.shape.empty ( ) )
		return false;

	fonts::outline placed = out.shape;

	fonts::outline_transform ( placed, where );

	fonts::extent box = fonts::outline_extent ( placed );

	if ( box.any ) {

		fonts::extent_add ( walk.box, box.x_least, box.y_least );
		fonts::extent_add ( walk.box, box.x_most, box.y_most );

	}

	return true;

}

void ink::letters_cut ( letter_walk& walk, int64_t at, const fonts::placement& where, int32_t depth, cutout& out ) {

	const fonts::view& table = walk.font->colr;
	fonts::tint_paint kind = fonts::tints_paint_kind ( table.u8 ( at ) );

	if ( depth > TINTS_DEPTH_MOST || ++walk.steps > LETTERS_ITEMS_MOST )
		return;

	if ( kind == fonts::tint_paint::GLYPH ) {

		cut_shape one;

		one.where = where;

		if ( letters_shape ( walk, table.u16 ( at + 4 ), where, one.line ) )
			out.shapes.push ( stock::move ( one ) );

	} else if ( kind == fonts::tint_paint::LAYERS ) {

		int64_t list = table.u32 ( 18 );
		int64_t first = table.u32 ( at + 2 );

		for ( int32_t i = 0; i < table.u8 ( at + 1 ) && list != 0 && first + i < table.u32 ( list ); i++ )
			letters_cut ( walk, list + table.u32 ( list + 4 + ( first + i ) * 4 ), where, depth + 1, out );

	} else if ( kind == fonts::tint_paint::LETTER ) {

		if ( int64_t paint = fonts::tints_paint ( *walk.font, table.u16 ( at + 1 ) ) )
			letters_cut ( walk, paint, where, depth + 1, out );

	} else if ( kind == fonts::tint_paint::MIX ) {

		letters_cut ( walk, at + table.u24 ( at + 5 ), where, depth + 1, out );
		letters_cut ( walk, at + table.u24 ( at + 1 ), where, depth + 1, out );

	} else if ( kind >= fonts::tint_paint::MATRIX ) {

		letters_cut ( walk, at + table.u24 ( at + 1 ), placement_joined ( where, letters_move ( table, at, kind ) ), depth + 1, out );

	}

}

void ink::letters_inside ( letter_walk& walk, int64_t at, int64_t within, const fonts::placement& where, int32_t depth ) {

	paint plain;
	item open;
	item close;

	open.kind = item_kind::OPEN;
	close.kind = item_kind::CLOSE;

	if ( letters_fill ( walk, within, where, depth, plain ) ) {

		close.opacity = plain.kind == paint_kind::FLAT ? plain.color [ 3 ] : 1.0f;

	} else {

		cutout cut;

		letters_cut ( walk, within, where, depth, cut );
		walk.out->cuts.push ( stock::move ( cut ) );
		close.cut = walk.out->cuts.count ( ) - 1;

	}

	walk.out->items.push ( stock::move ( open ) );
	letters_walk ( walk, at, where, depth + 1 );
	walk.out->items.push ( stock::move ( close ) );

}

void ink::letters_mix ( letter_walk& walk, int64_t at, const fonts::placement& where, int32_t depth ) {

	const fonts::view& table = walk.font->colr;
	int64_t above = at + table.u24 ( at + 1 );
	int64_t under = at + table.u24 ( at + 5 );
	letter_mix how = static_cast < letter_mix > ( table.u8 ( at + 4 ) );

	switch ( how ) {

		case letter_mix::CLEAR:
			break;

		case letter_mix::ABOVE:
		case letter_mix::ABOVE_OUT:
			letters_walk ( walk, above, where, depth + 1 );
			break;

		case letter_mix::UNDER:
		case letter_mix::UNDER_OUT:
			letters_walk ( walk, under, where, depth + 1 );
			break;

		case letter_mix::BEHIND:
			letters_walk ( walk, above, where, depth + 1 );
			letters_walk ( walk, under, where, depth + 1 );
			break;

		case letter_mix::ABOVE_IN:
			letters_inside ( walk, above, under, where, depth );
			break;

		case letter_mix::UNDER_IN:
			letters_inside ( walk, under, above, where, depth );
			break;

		case letter_mix::ON_TOP:
			letters_walk ( walk, under, where, depth + 1 );
			letters_inside ( walk, above, under, where, depth );
			break;

		case letter_mix::BEHIND_TOP:
			letters_walk ( walk, above, where, depth + 1 );
			letters_inside ( walk, under, above, where, depth );
			break;

		default:
			letters_walk ( walk, under, where, depth + 1 );
			letters_walk ( walk, above, where, depth + 1 );
			break;

	}

}

void ink::letters_walk ( letter_walk& walk, int64_t at, const fonts::placement& where, int32_t depth ) {

	const fonts::view& table = walk.font->colr;
	fonts::tint_paint kind = fonts::tints_paint_kind ( table.u8 ( at ) );
	item one;

	if ( depth > TINTS_DEPTH_MOST || ++walk.steps > LETTERS_ITEMS_MOST || !table.holds ( at, 1 ) )
		return;

	if ( kind == fonts::tint_paint::LAYERS ) {

		int64_t list = table.u32 ( 18 );
		int64_t first = table.u32 ( at + 2 );

		for ( int32_t i = 0; i < table.u8 ( at + 1 ) && list != 0 && first + i < table.u32 ( list ); i++ )
			letters_walk ( walk, list + table.u32 ( list + 4 + ( first + i ) * 4 ), where, depth + 1 );

	} else if ( kind == fonts::tint_paint::LETTER ) {

		if ( int64_t paint = fonts::tints_paint ( *walk.font, table.u16 ( at + 1 ) ) )
			letters_walk ( walk, paint, where, depth + 1 );

	} else if ( kind == fonts::tint_paint::MIX ) {

		letters_mix ( walk, at, where, depth );

	} else if ( kind == fonts::tint_paint::GLYPH ) {

		int64_t inside = at + table.u24 ( at + 1 );

		if ( letters_fill ( walk, inside, where, depth + 1, one.fill ) ) {

			one.where = where;

			if ( letters_shape ( walk, table.u16 ( at + 4 ), where, one.line ) )
				walk.out->items.push ( stock::move ( one ) );

			return;

		}

		cutout cut;
		cut_shape edge;
		item close;

		edge.where = where;

		if ( !letters_shape ( walk, table.u16 ( at + 4 ), where, edge.line ) )
			return;

		cut.shapes.push ( stock::move ( edge ) );
		walk.out->cuts.push ( stock::move ( cut ) );
		one.kind = item_kind::OPEN;
		close.kind = item_kind::CLOSE;
		close.cut = walk.out->cuts.count ( ) - 1;
		walk.out->items.push ( stock::move ( one ) );
		letters_walk ( walk, inside, where, depth + 1 );
		walk.out->items.push ( stock::move ( close ) );

	} else if ( kind >= fonts::tint_paint::MATRIX ) {

		letters_walk ( walk, at + table.u24 ( at + 1 ), placement_joined ( where, letters_move ( table, at, kind ) ), depth + 1 );

	} else if ( letters_fill ( walk, at, where, depth, one.fill ) ) {

		float reach = static_cast < float > ( walk.font->units_per_em ) * LETTERS_REACH;

		path_box ( one.line, -reach, -reach, reach * 2.0f, reach * 2.0f, 0.0f, 0.0f );
		walk.out->items.push ( stock::move ( one ) );

	}

}

bool ink::letters_drawing ( letter_walk& walk, uint32_t glyph, drawing& out ) {

	const fonts::view& table = walk.font->colr;
	int64_t record = 0;

	walk.out = &out;

	if ( int64_t paint = fonts::tints_paint ( *walk.font, glyph ) )
		letters_walk ( walk, paint, fonts::placement ( ), 0 );
	else
		record = fonts::tints_record ( *walk.font, glyph );

	for ( int32_t i = 0; record != 0 && i < table.u16 ( record + 4 ); i++ ) {

		int64_t at = table.u32 ( 8 ) + ( static_cast < int64_t > ( table.u16 ( record + 2 ) ) + i ) * 4;
		item one;

		if ( !letters_shape ( walk, table.u16 ( at ), one.where, one.line ) )
			continue;

		one.fill.kind = paint_kind::FLAT;
		fonts::tints_color ( *walk.font, table.u16 ( at + 2 ), walk.ink, one.fill.color );
		walk.inked = walk.inked || table.u16 ( at + 2 ) == TINTS_TEXT;
		out.items.push ( stock::move ( one ) );

	}

	return walk.box.any && !out.items.empty ( );

}

void ink::letters_place ( drawing& of, const fonts::placement& by ) {

	fonts::placement back;

	if ( !placement_back ( by, back ) )
		return;

	for ( item& one : of.items ) {

		one.where = placement_joined ( by, one.where );
		one.fill.back = placement_joined ( one.fill.back, back );

	}

	for ( cutout& cut : of.cuts )
		for ( cut_shape& one : cut.shapes )
			one.where = placement_joined ( by, one.where );

}

bool ink::letters_drawn ( const fonts::face& font, uint32_t glyph, float pixels_per_em, const float* ink, letter_picture& out ) {

	letter_walk walk;
	drawing made;
	fonts::placement where;
	float scale = pixels_per_em / static_cast < float > ( font.units_per_em );

	walk.font = &font;
	walk.ink = ink;

	if ( !letters_drawing ( walk, glyph, made ) || !stock::is_finite ( walk.box.x_least + walk.box.x_most + walk.box.y_least + walk.box.y_most ) )
		return false;

	double left = stock::floor ( static_cast < double > ( walk.box.x_least ) * scale );
	double right = stock::ceil ( static_cast < double > ( walk.box.x_most ) * scale );
	double top = stock::floor ( static_cast < double > ( -walk.box.y_most ) * scale );
	double bottom = stock::ceil ( static_cast < double > ( -walk.box.y_least ) * scale );

	if ( right - left < 1.0 || bottom - top < 1.0 || right - left > LETTERS_SIDE_MOST || bottom - top > LETTERS_SIDE_MOST || stock::abs ( left ) > 1.0e6 || stock::abs ( top ) > 1.0e6 )
		return false;

	where.xx = scale;
	where.yy = -scale;
	where.dx = static_cast < float > ( -left );
	where.dy = static_cast < float > ( -top );
	letters_place ( made, where );
	out.left = static_cast < int32_t > ( left );
	out.top = static_cast < int32_t > ( top );
	out.width = static_cast < int32_t > ( right - left );
	out.height = static_cast < int32_t > ( bottom - top );
	out.inked = walk.inked;
	out.rgba.fill ( out.width * out.height * 4, 0 );
	made.width = static_cast < float > ( out.width );
	made.height = static_cast < float > ( out.height );

	return painting_run ( made, out.width, out.height, out.rgba.data ( ) );

}

bool ink::letters_opened ( const fonts::face& font, uint32_t glyph, float pixels_per_em, letter_picture& out ) {

	fonts::tint_picture found;
	image::picture whole;
	image::picture plain;
	image::picture sized;
	stock::text why;

	if ( !fonts::tints_picture ( font, glyph, pixels_per_em, found ) || !image::decoding_read ( found.bytes.bytes, found.bytes.size, nullptr, whole, why ) || !image::convert ( whole, image::layout::RGBA8, plain ) )
		return false;

	float scale = pixels_per_em / found.per_em;
	int32_t width = stock::max ( stock::round_to_int32 ( static_cast < float > ( plain.width ) * scale ), 1 );
	int32_t height = stock::max ( stock::round_to_int32 ( static_cast < float > ( plain.height ) * scale ), 1 );

	if ( width > LETTERS_SIDE_MOST || height > LETTERS_SIDE_MOST || !image::resize ( plain, width, height, image::filter::LANCZOS, sized ) || sized.form != image::layout::RGBA8 )
		return false;

	out.width = width;
	out.height = height;
	out.left = stock::round_to_int32 ( static_cast < float > ( found.left ) * scale );
	out.top = -stock::round_to_int32 ( static_cast < float > ( found.up + ( found.from_bottom ? plain.height : 0 ) ) * scale );
	out.rgba.clear ( );

	for ( int32_t y = 0; y < height; y++ )
		out.rgba.add ( sized.row ( y ), width * 4 );

	return true;

}

bool ink::letters_paint ( const fonts::face& font, uint32_t glyph, float pixels_per_em, const float* ink, letter_picture& out ) {

	out = letter_picture ( );

	if ( font.units_per_em <= 0 || !( pixels_per_em > 0.0f ) )
		return false;

	fonts::tint_kind kind = fonts::tints_kind ( font, glyph );

	return kind == fonts::tint_kind::PICTURE ? letters_opened ( font, glyph, pixels_per_em, out ) : kind != fonts::tint_kind::NONE && letters_drawn ( font, glyph, pixels_per_em, ink, out );

}

const ink::letter_picture* ink::letters_find ( letter_shelf& shelf, const fonts::face& font, uint32_t face_id, uint32_t glyph, float pixels_per_em, const float* ink ) {

	uint64_t key = fonts::atlas_key ( face_id, glyph, pixels_per_em, 0 );
	int32_t at = stock::lookup_find ( shelf.found, key );

	if ( at >= 0 ) {

		const letter_picture& held = shelf.pictures [ at ];

		if ( !held.inked || ( held.ink [ 0 ] == ink [ 0 ] && held.ink [ 1 ] == ink [ 1 ] && held.ink [ 2 ] == ink [ 2 ] ) )
			return &held;

		key = stock::hash_bytes ( ink, sizeof ( float ) * 3, key );
		at = stock::lookup_find ( shelf.found, key );

		if ( at >= 0 )
			return &shelf.pictures [ at ];

	}

	if ( shelf.bytes > LETTERS_BYTES_MOST )
		shelf = letter_shelf ( );

	letter_picture made;

	if ( !letters_paint ( font, glyph, pixels_per_em, ink, made ) )
		made = letter_picture ( );

	for ( int32_t i = 0; i < 3; i++ )
		made.ink [ i ] = ink [ i ];

	made.name = stock::writer ( ).add ( "letter:" ).number ( static_cast < int64_t > ( key ) ).take ( );
	shelf.bytes += made.rgba.count ( );
	shelf.pictures.push ( stock::move ( made ) );
	stock::lookup_set ( shelf.found, key, shelf.pictures.count ( ) - 1 );

	return &shelf.pictures.back ( );

}