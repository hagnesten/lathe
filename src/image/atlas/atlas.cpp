#include "image/atlas/atlas.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/containers/table/table.h"
#include "stock/essentials/basics/basics.h"
#include "stock/formats/lines/lines.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool image::atlas_read ( const char* letters, int64_t size, atlas& out, stock::text& why ) {

	stock::json_document json;

	out = atlas ( );

	if ( size > ATLAS_LETTERS_MOST ) {

		why = stock::text ( "the sprite sheet file is larger than Lathe reads" );

		return false;

	}

	int32_t mark = stock::length ( ATLAS_CELS );

	if ( size > mark && stock::bytes_equal ( letters, ATLAS_CELS, mark ) )
		return atlas_cels_read ( letters, static_cast < int32_t > ( size ), out, why );

	if ( !stock::json_read ( letters, static_cast < int32_t > ( size ), json ) ) {

		why = stock::writer ( ).add ( "line " ).number ( json.line ).add ( ": " ).add ( json.problem ).take ( );

		return false;

	}

	int32_t meta = stock::json_member ( json, 0, "meta" );
	int32_t textures = stock::json_member ( json, 0, "textures" );

	if ( stock::json_kind_of ( json, textures ) == stock::json_kind::LIST ) {

		for ( int32_t node = json.nodes [ textures ].first; node != JSON_NO_NODE; node = json.nodes [ node ].next )
			if ( !atlas_page_read ( json, stock::json_member ( json, node, "frames" ), stock::json_text_of ( json, stock::json_member ( json, node, "image" ) ), out, why ) )
				return false;

	} else if ( !atlas_page_read ( json, stock::json_member ( json, 0, "frames" ), stock::json_text_of ( json, stock::json_member ( json, meta, "image" ) ), out, why ) ) {

		return false;

	}

	atlas_more_read ( json, meta, out );

	if ( !out.pages.empty ( ) )
		out.image = out.pages [ 0 ];

	if ( out.frames.empty ( ) ) {

		why = stock::text ( "the sprite sheet has no frames" );

		return false;

	}

	int32_t tags = stock::json_member ( json, meta, "frameTags" );

	if ( stock::json_kind_of ( json, tags ) == stock::json_kind::LIST && json.nodes [ tags ].count > 0 )
		return atlas_tags_read ( json, tags, out, why );

	if ( out.pages.count ( ) > 1 )
		atlas_gather ( out );

	atlas_tags_named ( out );

	return true;

}

bool image::atlas_cels_read ( const char* letters, int32_t size, atlas& out, stock::text& why ) {

	stock::lines_document read;
	int64_t sheet [ 2 ] = { 1, 1 };
	int64_t sides [ 2 ] = { };

	if ( !stock::lines_read ( letters, size, read ) ) {

		why = read.problem;

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		int64_t box [ 4 ] = { };

		if ( stock::lines_word_is ( read, line, 0, "sheet" ) && ( !stock::lines_whole ( read, line, 1, 1, 256, sheet [ 0 ] ) || !stock::lines_whole ( read, line, 2, 1, 256, sheet [ 1 ] ) ) )
			return atlas_fail ( stock::text ( "sheet" ), "is not a number of cells across and down", why );

		if ( stock::lines_word_is ( read, line, 0, "size" ) && ( !stock::lines_whole ( read, line, 1, 1, ASEPRITE_SIDE_MOST, sides [ 0 ] ) || !stock::lines_whole ( read, line, 2, 1, ASEPRITE_SIDE_MOST, sides [ 1 ] ) ) )
			return atlas_fail ( stock::text ( "size" ), "is not a width and a height Lathe reads", why );

		if ( !stock::lines_word_is ( read, line, 0, "cell" ) )
			continue;

		for ( int32_t i = 0; i < 4; i++ )
			if ( !stock::lines_whole ( read, line, 1 + i, i < 2 ? 0 : 1, sides [ i & 1 ], box [ i ] ) )
				return atlas_fail ( stock::text ( "cell" ), "is not a left, top, width and height inside the picture", why );

		if ( out.frames.count ( ) >= ATLAS_CELS_MOST || box [ 0 ] + box [ 2 ] > sides [ 0 ] || box [ 1 ] + box [ 3 ] > sides [ 1 ] )
			return atlas_fail ( stock::text ( "cell" ), "lies outside the picture or is one more than Lathe reads", why );

		atlas_frame frame;

		frame.from = { static_cast < int32_t > ( box [ 0 ] ), static_cast < int32_t > ( box [ 1 ] ), static_cast < int32_t > ( box [ 2 ] ), static_cast < int32_t > ( box [ 3 ] ) };
		out.frames.push ( frame );

	}

	int64_t wide = sides [ 0 ] / sheet [ 0 ];
	int64_t high = sides [ 1 ] / sheet [ 1 ];
	int64_t cells = stock::min < int64_t > ( sheet [ 0 ] * sheet [ 1 ], ATLAS_CELS_MOST );

	if ( out.frames.empty ( ) && ( wide < 1 || high < 1 ) ) {

		why = stock::text ( "the cel sheet does not tell the size of its picture" );

		return false;

	}

	for ( int64_t i = out.frames.empty ( ) ? 0 : cells; i < cells; i++ ) {

		atlas_frame frame;

		frame.from = { static_cast < int32_t > ( i % sheet [ 0 ] * wide ), static_cast < int32_t > ( i / sheet [ 0 ] * high ), static_cast < int32_t > ( wide ), static_cast < int32_t > ( high ) };
		out.frames.push ( frame );

	}

	for ( int32_t i = 0; i < out.frames.count ( ); i++ ) {

		atlas_frame& frame = out.frames [ i ];

		frame.name = stock::writer ( ).number ( i ).take ( );
		frame.to.width = frame.width = frame.from.width;
		frame.to.height = frame.height = frame.from.height;
		out.width = stock::max ( out.width, frame.width );
		out.height = stock::max ( out.height, frame.height );

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		int64_t at = 0;
		stock::text name;

		if ( stock::lines_word_is ( read, line, 0, "frame" ) && stock::lines_word_is ( read, line, 2, "name" ) && stock::lines_whole ( read, line, 1, 0, out.frames.count ( ) - 1, at ) && stock::lines_words ( read, line, 3, name ) )
			out.frames [ static_cast < int32_t > ( at ) ].name = name;

	}

	out.pages.push ( stock::text ( ) );

	return true;

}

bool image::atlas_page_read ( const stock::json_document& json, int32_t frames, const char* picture, atlas& out, stock::text& why ) {

	stock::json_kind kind = stock::json_kind_of ( json, frames );

	if ( kind != stock::json_kind::OBJECT && kind != stock::json_kind::LIST ) {

		why = stock::text ( "this JSON file is not a sprite sheet: it has no frames" );

		return false;

	}

	for ( int32_t node = json.nodes [ frames ].first; node != JSON_NO_NODE; node = json.nodes [ node ].next ) {

		const char* name = kind == stock::json_kind::OBJECT ? stock::json_key_of ( json, node ) : stock::json_text_of ( json, stock::json_member ( json, node, "filename" ) );
		atlas_frame frame;

		frame.name = stock::text ( name ? name : "" );
		frame.page = out.pages.count ( );

		if ( out.frames.count ( ) >= ASEPRITE_FRAMES_MOST )
			return atlas_fail ( frame.name, "is one more than Lathe reads", why );

		if ( !atlas_frame_read ( json, node, frame, why ) )
			return false;

		out.width = stock::max ( out.width, frame.width );
		out.height = stock::max ( out.height, frame.height );
		out.frames.push ( stock::move ( frame ) );

	}

	out.pages.push ( stock::text ( picture ? picture : "" ) );

	return true;

}

void image::atlas_more_read ( const stock::json_document& json, int32_t meta, atlas& out ) {

	int32_t related = stock::json_member ( json, meta, "related_multi_packs" );

	if ( stock::json_kind_of ( json, related ) != stock::json_kind::LIST )
		return;

	for ( int32_t node = json.nodes [ related ].first; node != JSON_NO_NODE; node = json.nodes [ node ].next ) {

		stock::text name ( stock::json_text_of ( json, node ) );

		if ( !name.empty ( ) && out.more.find ( name ) < 0 )
			out.more.push ( stock::move ( name ) );

	}

}

bool image::atlas_join ( atlas& into, const atlas& from, stock::text& why ) {

	int32_t pages = into.pages.count ( );

	if ( into.frames.count ( ) + from.frames.count ( ) > ASEPRITE_FRAMES_MOST ) {

		why = stock::text ( "the sprite sheet's files have more frames than Lathe reads" );

		return false;

	}

	for ( const stock::text& one : from.pages )
		into.pages.push ( one );

	for ( const atlas_frame& one : from.frames ) {

		atlas_frame frame = one;

		frame.page += pages;
		into.frames.push ( stock::move ( frame ) );

	}

	into.width = stock::max ( into.width, from.width );
	into.height = stock::max ( into.height, from.height );
	into.tags.clear ( );
	atlas_gather ( into );
	atlas_tags_named ( into );

	return true;

}

void image::atlas_gather ( atlas& out ) {

	stock::table < stock::text, int32_t > stems;
	stock::list < atlas_number > places;
	stock::list < atlas_frame > ordered;

	for ( int32_t i = 0; i < out.frames.count ( ); i++ ) {

		int32_t number = 0;
		int32_t size = atlas_stem ( out.frames [ i ].name, number );
		stock::text stem = out.frames [ i ].name.part ( 0, size );
		const int32_t* before = size > 0 ? stems.find ( stem ) : nullptr;

		places.push ( atlas_number { i, before ? *before : i } );

		if ( size > 0 && !before )
			stems.set ( stem, i );

	}

	stock::sort_stable ( places, [ ] ( const atlas_number& a, const atlas_number& b ) { return a.number < b.number; } );

	for ( const atlas_number& one : places )
		ordered.push ( stock::move ( out.frames [ one.frame ] ) );

	out.frames = stock::move ( ordered );

}

bool image::atlas_fail ( const stock::text& name, const char* what, stock::text& why ) {

	why = stock::writer ( ).add ( "the frame " ).add ( name ).letter ( ' ' ).add ( what ).take ( );

	return false;

}

bool image::atlas_whole ( const stock::json_document& json, int32_t object, const char* name, int32_t& out ) {

	double value = stock::json_number_of ( json, stock::json_member ( json, object, name ), -1.0 );

	if ( !( value >= 0.0 && value <= ASEPRITE_SIDE_MOST ) )
		return false;

	out = static_cast < int32_t > ( value );

	return static_cast < double > ( out ) == value;

}

bool image::atlas_box_read ( const stock::json_document& json, int32_t object, atlas_box& out ) {

	return atlas_whole ( json, object, "x", out.x ) && atlas_whole ( json, object, "y", out.y ) && atlas_whole ( json, object, "w", out.width ) && atlas_whole ( json, object, "h", out.height );

}

bool image::atlas_frame_read ( const stock::json_document& json, int32_t node, atlas_frame& out, stock::text& why ) {

	int32_t source = stock::json_member ( json, node, "sourceSize" );
	int32_t placed = stock::json_member ( json, node, "spriteSourceSize" );

	if ( !atlas_box_read ( json, stock::json_member ( json, node, "frame" ), out.from ) )
		return atlas_fail ( out.name, "has no whole place and size in the picture", why );

	out.turned = stock::json_truth_of ( json, stock::json_member ( json, node, "rotated" ), false );
	out.duration = static_cast < int32_t > ( stock::clamp ( stock::json_integer_of ( json, stock::json_member ( json, node, "duration" ), ATLAS_DURATION ), static_cast < int64_t > ( 1 ), static_cast < int64_t > ( ATLAS_DURATION_MOST ) ) );
	out.width = out.from.width;
	out.height = out.from.height;

	if ( source != JSON_NO_NODE && ( !atlas_whole ( json, source, "w", out.width ) || !atlas_whole ( json, source, "h", out.height ) ) )
		return atlas_fail ( out.name, "has a source size Lathe does not read", why );

	if ( placed != JSON_NO_NODE && ( !atlas_whole ( json, placed, "x", out.to.x ) || !atlas_whole ( json, placed, "y", out.to.y ) ) )
		return atlas_fail ( out.name, "has a place in its source that is not a whole number from 0", why );

	out.to.width = out.from.width;
	out.to.height = out.from.height;

	if ( out.width <= 0 || out.height <= 0 || out.to.x + out.to.width > out.width || out.to.y + out.to.height > out.height )
		return atlas_fail ( out.name, "does not fit in its own source size", why );

	return true;

}

bool image::atlas_tags_read ( const stock::json_document& json, int32_t tags, atlas& out, stock::text& why ) {

	const char* directions [ ] = { "forward", "reverse", "pingpong", "pingpong_reverse" };

	for ( int32_t node = json.nodes [ tags ].first; node != JSON_NO_NODE; node = json.nodes [ node ].next ) {

		const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
		const char* direction = stock::json_text_of ( json, stock::json_member ( json, node, "direction" ) );
		int32_t repeat = stock::json_member ( json, node, "repeat" );
		stock::text written ( stock::json_text_of ( json, repeat ) );
		int64_t times = stock::json_integer_of ( json, repeat, 0 );
		aseprite_tag made;

		made.name = stock::text ( name ? name : "" );

		if ( !atlas_whole ( json, node, "from", made.from ) || !atlas_whole ( json, node, "to", made.to ) || made.from > made.to || made.to >= out.frames.count ( ) ) {

			why = stock::writer ( ).add ( "the tag " ).add ( made.name ).add ( " names frames the sprite sheet does not have" ).take ( );

			return false;

		}

		for ( int32_t i = 0; direction && i < 4; i++ )
			if ( stock::equal ( direction, directions [ i ] ) )
				made.direction = static_cast < uint8_t > ( i );

		if ( !written.empty ( ) )
			stock::scan_number ( written.get ( ), written.size ( ), times );

		made.repeat = static_cast < int32_t > ( stock::clamp ( times, static_cast < int64_t > ( 0 ), static_cast < int64_t > ( ATLAS_DURATION_MOST ) ) );
		out.tags.push ( stock::move ( made ) );

	}

	return true;

}

int32_t image::atlas_stem ( const stock::text& name, int32_t& number ) {

	stock::text ending = stock::path_extension ( name );
	int32_t end = name.size ( ) - ( ending.empty ( ) ? 0 : ending.size ( ) + 1 );
	int32_t from = end;

	while ( from > 0 && name [ from - 1 ] >= '0' && name [ from - 1 ] <= '9' )
		from--;

	if ( !stock::scan_number ( name.get ( ) + from, end - from, number ).fine )
		return 0;

	while ( from > 0 && ( name [ from - 1 ] == '_' || name [ from - 1 ] == '-' || name [ from - 1 ] == ' ' || name [ from - 1 ] == '/' || name [ from - 1 ] == '.' ) )
		from--;

	return from;

}

void image::atlas_tags_named ( atlas& out ) {

	stock::list < atlas_frame > ordered;
	int32_t next = 0;

	for ( int32_t from = 0; from < out.frames.count ( ); from = next ) {

		stock::list < atlas_number > numbers;
		int32_t number = 0;
		int32_t size = atlas_stem ( out.frames [ from ].name, number );
		stock::text stem = out.frames [ from ].name.part ( 0, size );

		numbers.push ( atlas_number { from, number } );

		for ( next = from + 1; size > 0 && next < out.frames.count ( ); next++ ) {

			if ( atlas_stem ( out.frames [ next ].name, number ) != size || !out.frames [ next ].name.starts ( stem.get ( ) ) )
				break;

			numbers.push ( atlas_number { next, number } );

		}

		stock::sort_stable ( numbers, [ ] ( const atlas_number& a, const atlas_number& b ) { return a.number < b.number; } );

		for ( const atlas_number& one : numbers )
			ordered.push ( stock::move ( out.frames [ one.frame ] ) );

		if ( numbers.count ( ) < 2 )
			continue;

		aseprite_tag made;

		made.name = stock::path_name ( stem );
		made.from = from;
		made.to = next - 1;
		out.tags.push ( stock::move ( made ) );

	}

	out.frames = stock::move ( ordered );

	if ( out.tags.count ( ) == 1 && out.tags [ 0 ].to - out.tags [ 0 ].from + 1 == out.frames.count ( ) )
		out.tags.clear ( );

}

int32_t image::atlas_frame_named ( const atlas& from, const char* name ) {

	for ( int32_t i = 0; i < from.frames.count ( ); i++ )
		if ( from.frames [ i ].name == name )
			return i;

	for ( int32_t i = 0; i < from.frames.count ( ); i++ )
		if ( stock::path_stem ( from.frames [ i ].name ) == name )
			return i;

	return -1;

}

bool image::atlas_cut ( const atlas_frame& frame, const picture* sheets, int32_t count, uint8_t* out ) {

	if ( frame.page >= count )
		return false;

	const picture& sheet = sheets [ frame.page ];
	int32_t wide = frame.turned ? frame.from.height : frame.from.width;
	int32_t high = frame.turned ? frame.from.width : frame.from.height;

	if ( frame.from.x + wide > sheet.width || frame.from.y + high > sheet.height )
		return false;

	for ( int32_t y = 0; y < frame.from.height; y++ )
		for ( int32_t x = 0; x < frame.from.width; x++ ) {

			int32_t column = frame.from.x + ( frame.turned ? wide - 1 - y : x );
			int32_t row = frame.from.y + ( frame.turned ? x : y );

			stock::bytes_copy ( out + ( static_cast < int64_t > ( y ) * frame.from.width + x ) * 4, sheet.row ( row ) + static_cast < int64_t > ( column ) * 4, 4 );

		}

	return true;

}

bool image::atlas_frames ( const atlas& from, const picture* sheets, int32_t count, aseprite_file& out, stock::text& why ) {

	aseprite_layer layer;
	int64_t held = 0;

	out = aseprite_file ( );
	out.width = from.width;
	out.height = from.height;
	out.tags = from.tags;
	layer.name = stock::text ( "Frames" );
	layer.flags = ASEPRITE_LAYER_VISIBLE;
	out.layers.push ( layer );

	if ( static_cast < int64_t > ( out.width ) * out.height > ASEPRITE_PIXELS_MOST ) {

		why = stock::text ( "the sprite sheet's frames are larger than Lathe reads" );

		return false;

	}

	for ( const atlas_frame& one : from.frames ) {

		int64_t bytes = static_cast < int64_t > ( one.from.width ) * one.from.height * 4;
		aseprite_cel cel;
		aseprite_frame shown;

		held += bytes;

		if ( held > ASEPRITE_BYTES_MOST )
			return atlas_fail ( one.name, "takes the sprite sheet past the size Lathe reads", why );

		shown.duration = one.duration;
		shown.first_cel = out.cels.count ( );
		shown.cel_count = bytes > 0 ? 1 : 0;
		cel.frame = out.frames.count ( );
		cel.x = ( from.width - one.width ) / 2 + one.to.x;
		cel.y = ( from.height - one.height ) / 2 + one.to.y;
		cel.width = one.from.width;
		cel.height = one.from.height;
		cel.data.resize ( static_cast < int32_t > ( bytes ) );

		if ( !atlas_cut ( one, sheets, count, cel.data.data ( ) ) )
			return atlas_fail ( one.name, "lies outside the picture", why );

		if ( bytes > 0 )
			out.cels.push ( stock::move ( cel ) );

		out.frames.push ( shown );

	}

	return true;

}

bool image::atlas_picture ( const atlas& from, const picture* sheets, int32_t count, const char* name, picture& out, stock::text& why ) {

	int32_t at = atlas_frame_named ( from, name );

	if ( at < 0 ) {

		why = stock::writer ( ).add ( "the sprite sheet has no frame named " ).add ( name ).take ( );

		return false;

	}

	const atlas_frame& one = from.frames [ at ];
	stock::list < uint8_t > pixels;

	if ( static_cast < int64_t > ( one.width ) * one.height > ASEPRITE_PIXELS_MOST )
		return atlas_fail ( one.name, "is larger than Lathe reads", why );

	pixels.resize ( one.from.width * one.from.height * 4 );

	if ( !atlas_cut ( one, sheets, count, pixels.data ( ) ) )
		return atlas_fail ( one.name, "lies outside the picture", why );

	if ( !out.create ( one.width, one.height, layout::RGBA8 ) )
		return atlas_fail ( one.name, "has no room in memory", why );

	stock::bytes_zero ( out.pixels, out.bytes ( ) );

	for ( int32_t y = 0; y < one.from.height; y++ )
		stock::bytes_copy ( out.row ( one.to.y + y ) + static_cast < int64_t > ( one.to.x ) * 4, pixels.data ( ) + static_cast < int64_t > ( y ) * one.from.width * 4, static_cast < int64_t > ( one.from.width ) * 4 );

	return true;

}