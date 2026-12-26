#include "ink/svg_parts/svg_parts.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "stock/codecs/base64/base64.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

fonts::extent ink::svg_parts_extent ( const svg_reader& reader, int32_t first, const fonts::placement& where ) {

	fonts::extent all;
	fonts::placement back;

	if ( !placement_back ( where, back ) )
		return all;

	for ( int32_t i = first; i < reader.into->items.count ( ); i++ ) {

		const item& one = reader.into->items [ i ];

		if ( one.kind != item_kind::SHAPE )
			continue;

		fonts::outline shape = one.line.shape;

		fonts::outline_transform ( shape, placement_joined ( back, one.where ) );

		fonts::extent box = fonts::outline_extent ( shape );

		if ( !box.any )
			continue;

		fonts::extent_add ( all, box.x_least, box.y_least );
		fonts::extent_add ( all, box.x_most, box.y_most );

	}

	return all;

}

int32_t ink::svg_parts_box ( svg_reader& reader, float x, float y, float width, float height, const fonts::placement& where ) {

	cutout made;
	cut_shape shape;

	shape.where = where;

	if ( width > 0.0f && height > 0.0f )
		path_box ( shape.line, x, y, width, height, 0.0f, 0.0f );

	made.shapes.push ( stock::move ( shape ) );
	reader.into->cuts.push ( stock::move ( made ) );

	return reader.into->cuts.count ( ) - 1;

}

bool ink::svg_parts_measured ( const svg_reader& reader, int32_t node, const char* name, bool fallback ) {

	const char* units = svg_inherited ( reader, node, name );

	return units ? stock::equal ( units, "objectBoundingBox" ) : fallback;

}

int32_t ink::svg_parts_region ( svg_reader& reader, int32_t node, const char* units, const fonts::extent& box, const fonts::placement& where ) {

	bool measured = svg_parts_measured ( reader, node, units, true );
	float across = box.x_most - box.x_least;
	float down = box.y_most - box.y_least;
	float x = SVG_PARTS_MASK_FROM;
	float y = SVG_PARTS_MASK_FROM;
	float width = SVG_PARTS_MASK_SIZE;
	float height = SVG_PARTS_MASK_SIZE;

	if ( measured ) {

		x = svg_length ( reader, node, "x", 1.0f, x ) * across + box.x_least;
		y = svg_length ( reader, node, "y", 1.0f, y ) * down + box.y_least;
		width = svg_length ( reader, node, "width", 1.0f, width ) * across;
		height = svg_length ( reader, node, "height", 1.0f, height ) * down;

	} else {

		x = svg_length ( reader, node, "x", reader.wide, x * reader.wide );
		y = svg_length ( reader, node, "y", reader.high, y * reader.high );
		width = svg_length ( reader, node, "width", reader.wide, width * reader.wide );
		height = svg_length ( reader, node, "height", reader.high, height * reader.high );

	}

	return svg_parts_box ( reader, x, y, width, height, where );

}

void ink::svg_parts_mask ( svg_reader& reader, int32_t node, const fonts::extent& box, const fonts::placement& where, int32_t depth ) {

	item open;
	item close;
	stock::text value;
	svg_look look;
	fonts::placement space = where;

	if ( reader.deep >= SVG_PARTS_DEEP_MOST )
		return;

	open.kind = item_kind::OPEN;
	close.kind = item_kind::MASK;
	close.alpha = svg_value ( reader, node, "mask-type", value ) && value == "alpha";
	close.cut = svg_parts_region ( reader, node, "maskUnits", box, where );
	look.fill = stock::text ( "black" );
	look.stroke = stock::text ( "none" );
	svg_look_read ( reader, node, look );

	if ( svg_parts_measured ( reader, node, "maskContentUnits", false ) )
		space = placement_joined ( where, { box.x_most - box.x_least, 0.0f, 0.0f, box.y_most - box.y_least, box.x_least, box.y_least } );

	reader.deep++;
	reader.into->items.push ( stock::move ( open ) );
	svg_children ( reader, node, space, look, depth + 1 );
	reader.into->items.push ( stock::move ( close ) );
	reader.deep--;

}

bool ink::svg_parts_data ( const char* link, stock::list < uint8_t >& out ) {

	if ( !link || !stock::starts ( link, "data:" ) )
		return false;

	stock::text all ( link );
	int32_t comma = all.find ( "," );
	stock::list < char > letters;

	if ( comma < 0 || all.part ( 0, comma ).find ( "base64" ) < 0 )
		return false;

	for ( int32_t i = comma + 1; i < all.size ( ); i++ )
		if ( !stock::xml_blank ( all [ i ] ) && all [ i ] != '=' )
			letters.push ( all [ i ] );

	return stock::base64_read ( letters.data ( ), letters.count ( ), out, stock::base64_form::STANDARD_BARE );

}

void ink::svg_parts_levels ( const image::picture& from, sheet& out ) {

	sheet_level first;

	first.width = from.width;
	first.height = from.height;

	for ( int32_t y = 0; y < from.height; y++ )
		first.rgba.add ( from.row ( y ), from.width * 4 );

	out.levels.push ( stock::move ( first ) );

	while ( out.levels.back ( ).width > 1 || out.levels.back ( ).height > 1 ) {

		const sheet_level& above = out.levels.back ( );
		sheet_level made;

		made.width = stock::max ( above.width / 2, 1 );
		made.height = stock::max ( above.height / 2, 1 );
		made.rgba.resize ( made.width * made.height * 4 );

		for ( int32_t i = 0; i < made.width * made.height; i++ ) {

			int32_t left = static_cast < int32_t > ( static_cast < int64_t > ( i % made.width ) * above.width / made.width );
			int32_t top = static_cast < int32_t > ( static_cast < int64_t > ( i / made.width ) * above.height / made.height );
			int32_t right = stock::max ( static_cast < int32_t > ( static_cast < int64_t > ( i % made.width + 1 ) * above.width / made.width ), left + 1 );
			int32_t bottom = stock::max ( static_cast < int32_t > ( static_cast < int64_t > ( i / made.width + 1 ) * above.height / made.height ), top + 1 );
			int32_t sums [ 4 ] = { 0, 0, 0, 0 };

			for ( int32_t y = top; y < bottom; y++ ) {

				for ( int32_t x = left; x < right; x++ ) {

					const uint8_t* texel = above.rgba.data ( ) + ( static_cast < int64_t > ( y ) * above.width + x ) * 4;

					for ( int32_t k = 0; k < 3; k++ )
						sums [ k ] += texel [ k ] * texel [ 3 ];

					sums [ 3 ] += texel [ 3 ];

				}

			}

			int32_t count = ( right - left ) * ( bottom - top );

			for ( int32_t k = 0; k < 3; k++ )
				made.rgba [ i * 4 + k ] = static_cast < uint8_t > ( sums [ 3 ] > 0 ? ( sums [ k ] + sums [ 3 ] / 2 ) / sums [ 3 ] : 0 );

			made.rgba [ i * 4 + 3 ] = static_cast < uint8_t > ( ( sums [ 3 ] + count / 2 ) / count );

		}

		out.levels.push ( stock::move ( made ) );

	}

}

int32_t ink::svg_parts_sheet ( svg_reader& reader, int32_t node ) {

	const int32_t* known = reader.shown.find ( node );

	if ( known )
		return *known;

	const char* link = svg_attribute ( reader, node, "href" );
	stock::list < uint8_t > bytes;
	stock::text why;
	image::picture read;
	image::picture plain;
	stock::text value;
	sheet made;
	int32_t at = -1;

	link = link ? link : svg_attribute ( reader, node, "xlink:href" );

	if ( !svg_parts_data ( link, bytes ) ) {

		svg_leave_out ( reader, "a picture that is not kept inside it" );

	} else if ( svg_is ( bytes.data ( ), bytes.count ( ) ) || !image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, read, why ) || !image::convert_for_file ( read, image::layout::RGBA8, plain ) ) {

		svg_leave_out ( reader, "a picture inside it that cannot be read" );

	} else if ( reader.sheet_bytes + plain.bytes ( ) > SVG_PARTS_SHEET_BYTES ) {

		svg_leave_out ( reader, "pictures inside it past 256 MB" );

	} else {

		svg_parts_levels ( plain, made );
		made.sharp = svg_value ( reader, node, "image-rendering", value ) && ( value == "pixelated" || value == "crisp-edges" || value == "optimizeSpeed" );
		reader.sheet_bytes += plain.bytes ( );
		reader.whole->sheets.push ( stock::move ( made ) );
		at = reader.whole->sheets.count ( ) - 1;

	}

	reader.shown.set ( node, at );

	return at;

}

void ink::svg_parts_picture ( svg_reader& reader, int32_t node, const fonts::placement& where, float opacity ) {

	int32_t at = svg_parts_sheet ( reader, node );

	if ( at < 0 )
		return;

	const sheet_level& from = reader.whole->sheets [ at ].levels [ 0 ];
	const char* given = svg_attribute ( reader, node, "preserveAspectRatio" );
	stock::text fits ( given ? given : "xMidYMid" );
	float own_wide = static_cast < float > ( from.width );
	float own_high = static_cast < float > ( from.height );
	float width = svg_length ( reader, node, "width", reader.wide, 0.0f );
	float height = svg_length ( reader, node, "height", reader.high, 0.0f );
	float x = svg_length ( reader, node, "x", reader.wide, 0.0f );
	float y = svg_length ( reader, node, "y", reader.high, 0.0f );
	item made;
	fonts::placement space;

	width = width > 0.0f ? width : height > 0.0f ? height * own_wide / own_high : own_wide;
	height = height > 0.0f ? height : width * own_high / own_wide;

	float across = width / own_wide;
	float down = height / own_high;
	bool slice = fits.find ( "slice" ) >= 0;

	if ( fits.find ( "none" ) < 0 )
		across = down = slice ? stock::max ( across, down ) : stock::min ( across, down );

	space.xx = across;
	space.yy = down;
	space.dx = x + ( width - own_wide * across ) * ( fits.find ( "xMin" ) >= 0 ? 0.0f : fits.find ( "xMax" ) >= 0 ? 1.0f : 0.5f );
	space.dy = y + ( height - own_high * down ) * ( fits.find ( "YMin" ) >= 0 ? 0.0f : fits.find ( "YMax" ) >= 0 ? 1.0f : 0.5f );

	if ( !placement_back ( placement_joined ( where, space ), made.fill.back ) )
		return;

	if ( slice )
		path_box ( made.line, x, y, width, height, 0.0f, 0.0f );
	else
		path_box ( made.line, space.dx, space.dy, own_wide * across, own_high * down, 0.0f, 0.0f );

	made.where = where;
	made.fill.kind = paint_kind::PICTURE;
	made.fill.sheet = at;
	made.fill.to = { own_wide, own_high };
	made.fill.strength = opacity;
	reader.into->items.push ( stock::move ( made ) );

}

bool ink::svg_parts_pattern ( svg_reader& reader, int32_t node, const path& line, const fonts::placement& where, paint& out ) {

	const char* names [ 4 ] = { "x", "y", "width", "height" };
	const float wholes [ 4 ] = { reader.wide, reader.high, reader.wide, reader.high };
	const char* turned = svg_inherited ( reader, node, "patternTransform" );
	bool measured = svg_parts_measured ( reader, node, "patternUnits", true );
	bool inside = svg_parts_measured ( reader, node, "patternContentUnits", false );
	fonts::extent box = fonts::outline_extent ( line.shape );
	float across = box.x_most - box.x_least;
	float down = box.y_most - box.y_least;
	float values [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	int32_t holder = node;
	int32_t viewed = node;

	out.kind = paint_kind::NONE;

	if ( reader.deep >= SVG_PARTS_DEEP_MOST || reader.into->tiles.count ( ) >= SVG_PARTS_TILES_MOST ) {

		svg_leave_out ( reader, "parts nested or repeated too often" );

		return true;

	}

	if ( ( measured || inside ) && ( !( across > 0.0f ) || !( down > 0.0f ) ) )
		return true;

	for ( int32_t i = 0; i < 4; i++ ) {

		word_reader words = words_begin ( svg_inherited ( reader, node, names [ i ] ) );

		if ( words.at )
			words_length ( words, measured ? 1.0f : wholes [ i ], values [ i ] );

		values [ i ] *= measured ? i % 2 == 0 ? across : down : 1.0f;

	}

	if ( measured ) {

		values [ 0 ] += box.x_least;
		values [ 1 ] += box.y_least;

	}

	if ( !( values [ 2 ] > 0.0f ) || !( values [ 3 ] > 0.0f ) )
		return true;

	for ( int32_t i = 0; i < SVG_DEPTH_MOST && holder != XML_NO_NODE && reader.page.nodes [ holder ].first == XML_NO_NODE; i++ )
		holder = svg_linked ( reader, holder );

	for ( int32_t i = 0; i < SVG_DEPTH_MOST && viewed != XML_NO_NODE && !svg_attribute ( reader, viewed, "viewBox" ); i++ )
		viewed = svg_linked ( reader, viewed );

	if ( holder == XML_NO_NODE )
		return true;

	drawing tile;
	drawing* before = reader.into;
	float reach = reader.reach;
	fonts::placement space = where;
	fonts::placement given;
	fonts::placement corner;
	fonts::placement content;
	fonts::placement back;
	svg_look look;

	if ( turned && words_transform ( turned, given ) )
		space = placement_joined ( space, given );

	corner.dx = values [ 0 ];
	corner.dy = values [ 1 ];

	if ( !placement_back ( placement_joined ( space, corner ), back ) )
		return true;

	if ( viewed != XML_NO_NODE )
		svg_view ( reader, viewed, values [ 2 ], values [ 3 ], content );
	else if ( inside )
		content = { across, 0.0f, 0.0f, down, box.x_least - values [ 0 ], box.y_least - values [ 1 ] };
	else
		content = { 1.0f, 0.0f, 0.0f, 1.0f, -values [ 0 ], -values [ 1 ] };

	tile.width = values [ 2 ];
	tile.height = values [ 3 ];
	tile.density = placement_scale ( space );
	look.fill = stock::text ( "black" );
	look.stroke = stock::text ( "none" );
	svg_look_read ( reader, holder, look );
	reader.into = &tile;
	reader.reach = 0.0f;
	reader.deep++;
	svg_children ( reader, holder, content, look, reader.deep );
	reader.deep--;
	tile.reach = reader.reach;
	reader.reach = reach;
	reader.into = before;

	if ( tile.items.empty ( ) || !( tile.density > 0.0f ) )
		return true;

	before->tiles.push ( stock::move ( tile ) );
	out.kind = paint_kind::TILE;
	out.sheet = before->tiles.count ( ) - 1;
	out.back = back;
	out.to = { values [ 2 ], values [ 3 ] };
	out.spread = paint_spread::REPEAT;

	return true;

}

fonts::point ink::svg_parts_unit ( float x, float y ) {

	float size = stock::sqrt ( x * x + y * y );

	return size > 0.0f ? fonts::point { x / size, y / size } : fonts::point ( );

}

void ink::svg_parts_corners ( const path& line, stock::list < svg_corner >& out ) {

	const fonts::outline& shape = line.shape;
	int32_t at = 0;
	int32_t run = -1;
	int32_t first = 0;

	for ( int32_t i = 0; i <= shape.steps.count ( ); i++ ) {

		bool ends = i == shape.steps.count ( ) || shape.steps [ i ] == fonts::outline_step::MOVE;

		if ( ends && run >= 0 && run < line.closed.count ( ) && line.closed [ run ] && out.count ( ) > first ) {

			fonts::point from = out.back ( ).at;
			fonts::point to = out [ first ].at;
			svg_corner last;

			last.at = to;

			if ( from.x != to.x || from.y != to.y )
				last.in = out.back ( ).out = svg_parts_unit ( to.x - from.x, to.y - from.y );
			else
				last.in = out.back ( ).in;

			last.out = out [ first ].out;
			out [ first ].in = last.in;

			if ( from.x == to.x && from.y == to.y )
				out.pop ( );

			out.push ( last );

		}

		if ( i == shape.steps.count ( ) )
			return;

		int32_t count = fonts::outline_step_points ( shape.steps [ i ] );
		const fonts::point* points = shape.points.data ( ) + at;
		svg_corner made;

		at += count;
		made.at = points [ count - 1 ];

		if ( ends ) {

			run++;
			first = out.count ( );
			out.push ( made );

			continue;

		}

		fonts::point from = out.back ( ).at;

		for ( int32_t k = 0; k < count && out.back ( ).out.x == 0.0f && out.back ( ).out.y == 0.0f; k++ )
			out.back ( ).out = svg_parts_unit ( points [ k ].x - from.x, points [ k ].y - from.y );

		for ( int32_t k = count - 1; k >= 0 && made.in.x == 0.0f && made.in.y == 0.0f; k-- )
			made.in = svg_parts_unit ( made.at.x - ( k > 0 ? points [ k - 1 ].x : from.x ), made.at.y - ( k > 0 ? points [ k - 1 ].y : from.y ) );

		out.push ( made );

	}

}

void ink::svg_parts_markers ( svg_reader& reader, const path& line, const fonts::placement& where, const svg_look& look, int32_t depth ) {

	int32_t nodes [ 3 ];
	bool any = false;
	stock::list < svg_corner > corners;

	for ( int32_t i = 0; i < 3; i++ ) {

		nodes [ i ] = look.markers [ i ].empty ( ) || look.markers [ i ] == "none" ? XML_NO_NODE : svg_target ( reader, look.markers [ i ].get ( ) );
		nodes [ i ] = nodes [ i ] != XML_NO_NODE && stock::equal ( svg_name ( reader, nodes [ i ] ), "marker" ) ? nodes [ i ] : XML_NO_NODE;
		any = any || nodes [ i ] != XML_NO_NODE;

	}

	if ( !any || line.shape.empty ( ) )
		return;

	if ( reader.deep >= SVG_PARTS_DEEP_MOST )
		return;

	svg_parts_corners ( line, corners );

	int32_t last = corners.count ( ) - 1;

	for ( int32_t i = 0; i <= last && i < SVG_PARTS_MARKERS_MOST; i++ ) {

		if ( i == 0 && nodes [ 0 ] != XML_NO_NODE )
			svg_parts_marker ( reader, nodes [ 0 ], corners [ i ], true, where, look, depth );

		if ( i > 0 && i < last && nodes [ 1 ] != XML_NO_NODE )
			svg_parts_marker ( reader, nodes [ 1 ], corners [ i ], false, where, look, depth );

		if ( i == last && nodes [ 2 ] != XML_NO_NODE )
			svg_parts_marker ( reader, nodes [ 2 ], corners [ i ], false, where, look, depth );

	}

}

void ink::svg_parts_marker ( svg_reader& reader, int32_t node, const svg_corner& corner, bool first, const fonts::placement& where, const svg_look& look, int32_t depth ) {

	const char* units = svg_attribute ( reader, node, "markerUnits" );
	const char* orient = svg_attribute ( reader, node, "orient" );
	float width = svg_length ( reader, node, "markerWidth", reader.wide, 3.0f );
	float height = svg_length ( reader, node, "markerHeight", reader.high, 3.0f );
	float size = units && stock::equal ( units, "userSpaceOnUse" ) ? 1.0f : look.with.width;
	float turn = 0.0f;
	stock::text value;
	svg_look own;
	fonts::placement view;
	fonts::placement placed;
	fonts::placement back;

	if ( !( width > 0.0f ) || !( height > 0.0f ) || !( size > 0.0f ) )
		return;

	if ( orient && stock::starts ( orient, "auto" ) ) {

		fonts::point along = svg_parts_unit ( corner.in.x + corner.out.x, corner.in.y + corner.out.y );

		if ( along.x == 0.0f && along.y == 0.0f )
			along = corner.out;

		turn = stock::atan2 ( along.y, along.x ) + ( first && stock::equal ( orient, "auto-start-reverse" ) ? 3.14159265f : 0.0f );

	} else if ( orient ) {

		word_reader words = words_begin ( orient );

		if ( words_real ( words, turn ) )
			turn *= 3.14159265f / 180.0f;

	}

	svg_view ( reader, node, width, height, view );
	placed.xx = stock::cos ( turn ) * size;
	placed.yx = stock::sin ( turn ) * size;
	placed.xy = -placed.yx;
	placed.yy = placed.xx;
	placed.dx = corner.at.x;
	placed.dy = corner.at.y;

	fonts::point held = fonts::placement_apply ( view, svg_length ( reader, node, "refX", reader.wide, 0.0f ), svg_length ( reader, node, "refY", reader.high, 0.0f ) );

	back.dx = -held.x;
	back.dy = -held.y;
	placed = placement_joined ( placement_joined ( where, placed ), back );
	own.fill = stock::text ( "black" );
	own.stroke = stock::text ( "none" );
	own.context [ 0 ] = look.fill;
	own.context [ 1 ] = look.stroke;
	svg_look_read ( reader, node, own );

	int32_t began = reader.into->items.count ( );

	reader.deep++;
	svg_children ( reader, node, placement_joined ( placed, view ), own, depth + 1 );
	reader.deep--;

	if ( began == reader.into->items.count ( ) || ( svg_value ( reader, node, "overflow", value ) && ( value == "visible" || value == "auto" ) ) )
		return;

	fonts::extent box = svg_parts_extent ( reader, began, placed );
	bool inside = box.x_least >= 0.0f && box.y_least >= 0.0f && box.x_most <= width && box.y_most <= height;

	for ( int32_t i = began; i < reader.into->items.count ( ); i++ )
		inside = inside && reader.into->items [ i ].stroke.kind == paint_kind::NONE;

	if ( inside )
		return;

	item open;
	item close;

	open.kind = item_kind::OPEN;
	close.kind = item_kind::CLOSE;
	close.cut = svg_parts_box ( reader, 0.0f, 0.0f, width, height, placed );
	reader.into->items.push ( stock::move ( open ) );

	for ( int32_t i = reader.into->items.count ( ) - 1; i > began; i-- )
		stock::swap ( reader.into->items [ i ], reader.into->items [ i - 1 ] );

	reader.into->items.push ( stock::move ( close ) );

}