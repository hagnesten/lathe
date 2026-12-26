#include "ink/svg/svg.h"
#include "ink/mixing/mixing.h"
#include "ink/painting/painting.h"
#include "ink/svg_effects/svg_effects.h"
#include "ink/svg_parts/svg_parts.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool ink::svg_is ( const uint8_t* bytes, int64_t size ) {

	const char* letters = reinterpret_cast < const char* > ( bytes );
	int64_t last = stock::min < int64_t > ( size, SVG_HEAD_MOST ) - 4;
	int64_t at = 0;

	if ( !bytes || size < 4 )
		return false;

	if ( bytes [ 0 ] == 0xEF && bytes [ 1 ] == 0xBB && bytes [ 2 ] == 0xBF )
		at = 3;

	while ( at < last && stock::xml_blank ( letters [ at ] ) )
		at++;

	if ( at >= last || letters [ at ] != '<' )
		return false;

	for ( ; at < last; at++ )
		if ( letters [ at ] == '<' && letters [ at + 1 ] == 's' && letters [ at + 2 ] == 'v' && letters [ at + 3 ] == 'g' )
			return true;

	return false;

}

bool ink::svg_read ( const uint8_t* bytes, int64_t size, drawing& out, stock::text& why ) {

	svg_reader reader;

	out = drawing ( );

	if ( size > 0x7FFFFFFF || !stock::xml_read ( reinterpret_cast < const char* > ( bytes ), static_cast < int32_t > ( size ), reader.page ) || reader.page.nodes.empty ( ) ) {

		why = stock::writer ( ).add ( "the drawing cannot be read: line " ).number ( reader.page.line ).add ( ": " ).add ( reader.page.problem.empty ( ) ? stock::text ( "it is empty" ) : reader.page.problem ).take ( );

		return false;

	}

	if ( !stock::equal ( svg_name ( reader, 0 ), "svg" ) ) {

		why = stock::text ( "the file is not an SVG drawing" );

		return false;

	}

	word_reader box = words_begin ( svg_attribute ( reader, 0, "viewBox" ) );
	float view [ 4 ] = { 0.0f, 0.0f, 0.0f, 0.0f };
	bool viewed = words_real ( box, view [ 0 ] ) && words_real ( box, view [ 1 ] ) && words_real ( box, view [ 2 ] ) && words_real ( box, view [ 3 ] ) && view [ 2 ] > 0.0f && view [ 3 ] > 0.0f;
	const char* wide = svg_attribute ( reader, 0, "width" );
	const char* high = svg_attribute ( reader, 0, "height" );

	reader.into = &out;
	reader.whole = &out;
	out.width = svg_length ( reader, 0, "width", viewed ? view [ 2 ] : SVG_PLAIN_SIDE, 0.0f );
	out.height = svg_length ( reader, 0, "height", viewed ? view [ 3 ] : SVG_PLAIN_SIDE, 0.0f );

	if ( !wide && !high ) {

		out.width = viewed ? view [ 2 ] : SVG_PLAIN_SIDE;
		out.height = viewed ? view [ 3 ] : SVG_PLAIN_SIDE;

	} else if ( !wide ) {

		out.width = viewed ? out.height * view [ 2 ] / view [ 3 ] : out.height;

	} else if ( !high ) {

		out.height = viewed ? out.width * view [ 3 ] / view [ 2 ] : out.width;

	}

	if ( !( out.width > 0.0f ) || !( out.height > 0.0f ) || out.width > SVG_SIDE_MOST || out.height > SVG_SIDE_MOST ) {

		why = stock::text ( "the drawing's width and height must be above 0 and up to 16384" );

		return false;

	}

	reader.wide = viewed ? view [ 2 ] : out.width;
	reader.high = viewed ? view [ 3 ] : out.height;
	svg_gather ( reader );

	svg_look look;
	fonts::placement where;

	look.fill = stock::text ( "black" );
	look.stroke = stock::text ( "none" );
	svg_look_read ( reader, 0, look );
	svg_view ( reader, 0, out.width, out.height, where );
	svg_children ( reader, 0, where, look, 0 );
	out.reach = reader.reach;

	return true;

}

bool ink::svg_picture ( const uint8_t* bytes, int64_t size, int32_t side, image::picture& out, stock::text& why ) {

	drawing read;
	int32_t width = 0;
	int32_t height = 0;

	if ( !svg_read ( bytes, size, read, why ) )
		return false;

	svg_fit ( read, side, width, height );

	if ( !out.create ( width, height, image::layout::RGBA8 ) || !painting_run ( read, width, height, out.pixels ) ) {

		why = stock::text ( "there is no room for the drawing" );

		return false;

	}

	return true;

}

void ink::svg_fit ( const drawing& of, int32_t side, int32_t& width, int32_t& height ) {

	float longest = stock::max ( of.width, of.height );
	float scale = side > 0 ? static_cast < float > ( side ) / longest : stock::min ( 1.0f, static_cast < float > ( PAINTING_SIDE_MOST ) / longest );

	width = stock::clamp ( stock::round_to_int32 ( of.width * scale ), 1, PAINTING_SIDE_MOST );
	height = stock::clamp ( stock::round_to_int32 ( of.height * scale ), 1, PAINTING_SIDE_MOST );

}

const char* ink::svg_name ( const svg_reader& reader, int32_t node ) {

	const char* name = reader.page.nodes [ node ].kind == stock::xml_kind::ELEMENT ? stock::xml_name_of ( reader.page, node ) : "";

	return stock::starts ( name, "svg:" ) ? name + 4 : name;

}

const char* ink::svg_attribute ( const svg_reader& reader, int32_t node, const char* name ) {

	return stock::xml_attribute_of ( reader.page, node, name );

}

void ink::svg_gather ( svg_reader& reader ) {

	for ( int32_t i = 0; i < reader.page.nodes.count ( ); i++ ) {

		if ( reader.page.nodes [ i ].kind != stock::xml_kind::ELEMENT )
			continue;

		const char* id = svg_attribute ( reader, i, "id" );

		if ( id && !reader.named.has ( stock::text ( id ) ) )
			reader.named.set ( stock::text ( id ), i );

		if ( stock::equal ( svg_name ( reader, i ), "style" ) ) {

			stock::writer words;

			stock::xml_inner_text ( reader.page, i, words );
			svg_rules ( reader, words.get ( ) );

		}

	}

}

void ink::svg_rules ( svg_reader& reader, const char* letters ) {

	stock::writer plain;

	for ( const char* at = letters; *at; at++ ) {

		if ( at [ 0 ] != '/' || at [ 1 ] != '*' ) {

			plain.letter ( *at );

			continue;

		}

		at += 2;

		while ( at [ 0 ] && ( at [ 0 ] != '*' || at [ 1 ] != '/' ) )
			at++;

		if ( !at [ 0 ] )
			break;

		at++;

	}

	stock::text all = plain.take ( );
	int32_t from = 0;

	while ( from < all.size ( ) ) {

		int32_t open = all.find ( "{", from );
		int32_t close = open < 0 ? -1 : all.find ( "}", open );

		if ( close < 0 )
			return;

		stock::text choices = all.part ( from, open - from );

		if ( choices.find ( "@" ) >= 0 )
			svg_leave_out ( reader, "@ rules in its style" );
		else
			svg_rule_parts ( reader, choices, all.part ( open + 1, close - open - 1 ) );

		from = close + 1;

	}

}

void ink::svg_rule_parts ( svg_reader& reader, const stock::text& choices, const stock::text& settings ) {

	int32_t began = 0;

	for ( int32_t i = 0; i <= choices.size ( ); i++ ) {

		if ( i < choices.size ( ) && choices [ i ] != ',' )
			continue;

		int32_t first = began;
		int32_t last = i;

		began = i + 1;

		while ( first < last && stock::xml_blank ( choices [ first ] ) )
			first++;

		while ( last > first && stock::xml_blank ( choices [ last - 1 ] ) )
			last--;

		if ( first == last )
			continue;

		svg_choice by = choices [ first ] == '.' ? svg_choice::CLASS : choices [ first ] == '#' ? svg_choice::ID : svg_choice::KIND;
		stock::text who = choices.part ( first + ( by == svg_choice::KIND ? 0 : 1 ), last - first - ( by == svg_choice::KIND ? 0 : 1 ) );
		bool plain = !who.empty ( );

		for ( int32_t k = 0; k < who.size ( ); k++ )
			plain = plain && !stock::xml_blank ( who [ k ] ) && who [ k ] != '.' && who [ k ] != '#' && who [ k ] != '>' && who [ k ] != ':' && who [ k ] != '[' && who [ k ] != '+';

		if ( !plain ) {

			svg_leave_out ( reader, "a style for nested or combined names" );

			continue;

		}

		int32_t at = 0;

		while ( at < settings.size ( ) ) {

			int32_t colon = settings.find ( ":", at );
			int32_t end = settings.find ( ";", at );

			end = end < 0 ? settings.size ( ) : end;

			if ( colon < 0 )
				break;

			if ( colon < end ) {

				svg_rule made;
				int32_t name = at;
				int32_t name_end = colon;
				int32_t value = colon + 1;
				int32_t value_end = end;

				while ( name < name_end && stock::xml_blank ( settings [ name ] ) )
					name++;

				while ( name_end > name && stock::xml_blank ( settings [ name_end - 1 ] ) )
					name_end--;

				while ( value < value_end && stock::xml_blank ( settings [ value ] ) )
					value++;

				while ( value_end > value && stock::xml_blank ( settings [ value_end - 1 ] ) )
					value_end--;

				made.by = by;
				made.who = who;
				made.name = settings.part ( name, name_end - name );
				made.value = settings.part ( value, value_end - value );
				reader.rules.push ( made );

			}

			at = end + 1;

		}

	}

}

bool ink::svg_setting ( const char* settings, const char* name, stock::text& out ) {

	int32_t size = stock::length ( name );
	bool found = false;

	while ( settings && *settings ) {

		while ( stock::xml_blank ( *settings ) || *settings == ';' )
			settings++;

		const char* end = settings;

		while ( *end && *end != ';' )
			end++;

		if ( stock::starts ( settings, name ) ) {

			const char* value = settings + size;

			while ( stock::xml_blank ( *value ) )
				value++;

			if ( *value == ':' ) {

				value++;

				while ( stock::xml_blank ( *value ) )
					value++;

				const char* last = end;

				while ( last > value && stock::xml_blank ( last [ -1 ] ) )
					last--;

				out = stock::text ( value, static_cast < int32_t > ( last - value ) );
				found = true;

			}

		}

		settings = end;

	}

	return found;

}

bool ink::svg_value ( const svg_reader& reader, int32_t node, const char* name, stock::text& out ) {

	if ( svg_setting ( svg_attribute ( reader, node, "style" ), name, out ) )
		return true;

	const char* classes = svg_attribute ( reader, node, "class" );
	const char* id = svg_attribute ( reader, node, "id" );
	const char* kind = svg_name ( reader, node );
	int32_t best = -1;

	for ( const svg_rule& rule : reader.rules ) {

		if ( static_cast < int32_t > ( rule.by ) < best || !( rule.name == name ) )
			continue;

		bool fits = false;

		if ( rule.by == svg_choice::KIND )
			fits = rule.who == kind || rule.who == "*";
		else if ( rule.by == svg_choice::ID )
			fits = id && rule.who == id;

		for ( const char* at = rule.by == svg_choice::CLASS ? classes : nullptr; at && *at && !fits; ) {

			while ( stock::xml_blank ( *at ) )
				at++;

			const char* end = at;

			while ( *end && !stock::xml_blank ( *end ) )
				end++;

			fits = end - at == rule.who.size ( ) && stock::bytes_equal ( at, rule.who.get ( ), end - at );
			at = end;

		}

		if ( fits ) {

			best = static_cast < int32_t > ( rule.by );
			out = rule.value;

		}

	}

	if ( best >= 0 )
		return true;

	const char* plain = svg_attribute ( reader, node, name );

	if ( plain )
		out = stock::text ( plain );

	return plain != nullptr;

}

void ink::svg_leave_out ( svg_reader& reader, const char* what ) {

	stock::text named ( what );

	if ( !reader.whole->left_out.has ( named ) )
		reader.whole->left_out.push ( named );

}

float ink::svg_length ( const svg_reader& reader, int32_t node, const char* name, float whole, float fallback ) {

	const char* letters = svg_attribute ( reader, node, name );
	word_reader words = words_begin ( letters );
	float value = fallback;

	return letters && words_length ( words, whole, value ) ? value : fallback;

}

int32_t ink::svg_target ( const svg_reader& reader, const char* link ) {

	if ( !link )
		return XML_NO_NODE;

	stock::text all ( link );
	int32_t from = all.find ( "#" );

	if ( from < 0 )
		return XML_NO_NODE;

	int32_t end = from + 1;

	while ( end < all.size ( ) && all [ end ] != ')' && all [ end ] != '"' && all [ end ] != '\'' )
		end++;

	const int32_t* found = reader.named.find ( all.part ( from + 1, end - from - 1 ) );

	return found ? *found : XML_NO_NODE;

}

int32_t ink::svg_linked ( const svg_reader& reader, int32_t node ) {

	const char* link = svg_attribute ( reader, node, "href" );

	return svg_target ( reader, link ? link : svg_attribute ( reader, node, "xlink:href" ) );

}

void ink::svg_look_read ( svg_reader& reader, int32_t node, svg_look& look ) {

	stock::text value;

	if ( svg_value ( reader, node, "color", value ) ) {

		word_reader words = words_begin ( value.get ( ) );

		words_color ( words, look.ink );

	}

	if ( svg_value ( reader, node, "fill", value ) && !( value == "inherit" ) )
		look.fill = value;

	if ( svg_value ( reader, node, "stroke", value ) && !( value == "inherit" ) )
		look.stroke = value;

	if ( look.fill == "context-fill" || look.fill == "context-stroke" )
		look.fill = stock::text ( look.context [ look.fill == "context-stroke" ? 1 : 0 ] );

	if ( look.stroke == "context-fill" || look.stroke == "context-stroke" )
		look.stroke = stock::text ( look.context [ look.stroke == "context-stroke" ? 1 : 0 ] );

	const char* places [ 3 ] = { "marker-start", "marker-mid", "marker-end" };
	bool all = svg_value ( reader, node, "marker", value );

	for ( int32_t i = 0; i < 3; i++ ) {

		stock::text own;

		if ( svg_value ( reader, node, places [ i ], own ) || all )
			look.markers [ i ] = own.empty ( ) ? value : own;

	}

	if ( svg_value ( reader, node, "fill-opacity", value ) )
		look.fill_strength = words_share ( value.get ( ), look.fill_strength );

	if ( svg_value ( reader, node, "stroke-opacity", value ) )
		look.stroke_strength = words_share ( value.get ( ), look.stroke_strength );

	if ( svg_value ( reader, node, "fill-rule", value ) )
		look.odd = value == "evenodd";

	if ( svg_value ( reader, node, "clip-rule", value ) )
		look.cut_odd = value == "evenodd";

	if ( svg_value ( reader, node, "visibility", value ) )
		look.hidden = value == "hidden" || value == "collapse";

	if ( svg_value ( reader, node, "stroke-width", value ) ) {

		word_reader words = words_begin ( value.get ( ) );

		words_length ( words, ( reader.wide + reader.high ) * 0.5f, look.with.width );

	}

	if ( svg_value ( reader, node, "stroke-miterlimit", value ) ) {

		word_reader words = words_begin ( value.get ( ) );

		words_real ( words, look.with.miter );

	}

	if ( svg_value ( reader, node, "stroke-linecap", value ) )
		look.with.cap = value == "round" ? pen_cap::ROUND : value == "square" ? pen_cap::SQUARE : pen_cap::BUTT;

	if ( svg_value ( reader, node, "stroke-linejoin", value ) )
		look.with.join = value == "round" ? pen_join::ROUND : value == "bevel" ? pen_join::BEVEL : pen_join::MITER;

	if ( svg_value ( reader, node, "stroke-dashoffset", value ) ) {

		word_reader words = words_begin ( value.get ( ) );

		words_length ( words, ( reader.wide + reader.high ) * 0.5f, look.with.dash_from );

	}

	if ( svg_value ( reader, node, "stroke-dasharray", value ) ) {

		word_reader words = words_begin ( value.get ( ) );
		stock::list < float > dashes;
		float dash = 0.0f;
		float whole = 0.0f;
		bool fine = true;

		while ( words_length ( words, ( reader.wide + reader.high ) * 0.5f, dash ) ) {

			fine = fine && dash >= 0.0f;
			whole += dash;
			dashes.push ( dash );

		}

		if ( !fine || !( whole > 0.0f ) )
			dashes.clear ( );

		int32_t count = dashes.count ( );

		for ( int32_t i = 0; i < count && count % 2 == 1; i++ )
			dashes.push ( float ( dashes [ i ] ) );

		look.with.dashes = dashes;

	}

}

bool ink::svg_view ( const svg_reader& reader, int32_t node, float width, float height, fonts::placement& out ) {

	word_reader box = words_begin ( svg_attribute ( reader, node, "viewBox" ) );
	float view [ 4 ] = { };

	out = fonts::placement ( );

	for ( float& each : view )
		if ( !words_real ( box, each ) )
			return false;

	if ( !( view [ 2 ] > 0.0f ) || !( view [ 3 ] > 0.0f ) )
		return false;

	const char* given = svg_attribute ( reader, node, "preserveAspectRatio" );
	stock::text fits ( given ? given : "xMidYMid" );
	float across = width / view [ 2 ];
	float down = height / view [ 3 ];

	if ( fits.find ( "none" ) < 0 ) {

		across = fits.find ( "slice" ) >= 0 ? stock::max ( across, down ) : stock::min ( across, down );
		down = across;

	}

	float spare_x = width - view [ 2 ] * across;
	float spare_y = height - view [ 3 ] * down;

	out.xx = across;
	out.yy = down;
	out.dx = -view [ 0 ] * across + spare_x * ( fits.find ( "xMin" ) >= 0 ? 0.0f : fits.find ( "xMax" ) >= 0 ? 1.0f : 0.5f );
	out.dy = -view [ 1 ] * down + spare_y * ( fits.find ( "YMin" ) >= 0 ? 0.0f : fits.find ( "YMax" ) >= 0 ? 1.0f : 0.5f );

	return true;

}

void ink::svg_children ( svg_reader& reader, int32_t node, const fonts::placement& where, const svg_look& look, int32_t depth ) {

	for ( int32_t at = reader.page.nodes [ node ].first; at != XML_NO_NODE; at = reader.page.nodes [ at ].next )
		if ( reader.page.nodes [ at ].kind == stock::xml_kind::ELEMENT )
			svg_walk ( reader, at, where, look, depth );

}

void ink::svg_walk ( svg_reader& reader, int32_t node, const fonts::placement& where, const svg_look& look, int32_t depth ) {

	const char* skipped [ 15 ] = { "defs", "symbol", "clipPath", "linearGradient", "radialGradient", "style", "title", "desc", "metadata", "sodipodi:namedview", "script", "marker", "filter", "mask", "pattern" };
	const char* missing [ 2 ] [ 2 ] = { { "text", "text" }, { "foreignObject", "foreign objects" } };
	const char* name = svg_name ( reader, node );

	if ( depth > SVG_DEPTH_MOST || reader.into->items.count ( ) >= SVG_ITEMS_MOST || reader.copies > SVG_ITEMS_MOST || ++reader.walked > SVG_WALKS_MOST ) {

		svg_leave_out ( reader, "parts nested or repeated too often" );

		return;

	}

	for ( const char* each : skipped )
		if ( stock::equal ( name, each ) )
			return;

	for ( const auto& each : missing ) {

		if ( stock::equal ( name, each [ 0 ] ) ) {

			svg_leave_out ( reader, each [ 1 ] );

			return;

		}

	}

	stock::text value;

	if ( svg_value ( reader, node, "display", value ) && value == "none" )
		return;

	svg_look own = look;
	fonts::placement placed = where;
	fonts::placement turned;

	svg_look_read ( reader, node, own );

	if ( svg_value ( reader, node, "transform", value ) ) {

		if ( words_transform ( value.get ( ), turned ) )
			placed = placement_joined ( where, turned );
		else
			svg_leave_out ( reader, "a transform that cannot be read" );

	}

	int32_t mask = svg_part ( reader, node, "mask", "mask" );
	int32_t filter = svg_part ( reader, node, "filter", "filter" );
	int32_t began = reader.into->items.count ( );
	mix_kind mix = mix_kind::NORMAL;
	bool picture = stock::equal ( name, "image" );

	if ( svg_value ( reader, node, "mix-blend-mode", value ) )
		mixing_named ( value.get ( ), mix );

	path line;
	fonts::placement seen = placed;
	bool shape = svg_shape ( reader, node, line );
	bool group = stock::equal ( name, "g" ) || stock::equal ( name, "a" ) || stock::equal ( name, "switch" ) || stock::equal ( name, "svg" ) || stock::equal ( name, "use" );
	float opacity = svg_value ( reader, node, "opacity", value ) ? words_share ( value.get ( ), 1.0f ) : 1.0f;
	int32_t cut = svg_value ( reader, node, "clip-path", value ) && !( value == "none" ) ? svg_cut ( reader, value, shape ? &line : nullptr, placed ) : -1;

	if ( ( !shape && !group && !picture ) || opacity <= 0.0f )
		return;

	bool both = shape && !( own.fill == "none" ) && !( own.stroke == "none" );
	bool marked = !own.markers [ 0 ].empty ( ) || !own.markers [ 1 ].empty ( ) || !own.markers [ 2 ].empty ( );
	bool layered = cut >= 0 || mask != XML_NO_NODE || filter != XML_NO_NODE || mix != mix_kind::NORMAL || ( opacity < 1.0f && ( group || both || ( shape && marked ) ) );
	float reach = reader.reach;

	reader.reach = 0.0f;

	if ( layered ) {

		item opened;

		opened.kind = item_kind::OPEN;
		reader.into->items.push ( stock::move ( opened ) );

	}

	if ( shape ) {

		if ( !own.hidden )
			svg_draw ( reader, line, placed, own, layered ? 1.0f : opacity );

		if ( !own.hidden && marked && !stock::equal ( name, "rect" ) && !stock::equal ( name, "circle" ) && !stock::equal ( name, "ellipse" ) )
			svg_parts_markers ( reader, line, placed, own, depth );

	} else if ( picture ) {

		if ( !own.hidden )
			svg_parts_picture ( reader, node, placed, layered ? 1.0f : opacity );

	} else if ( stock::equal ( name, "use" ) ) {

		int32_t target = svg_linked ( reader, node );
		fonts::placement moved;

		reader.copies++;
		moved.dx = svg_length ( reader, node, "x", reader.wide, 0.0f );
		moved.dy = svg_length ( reader, node, "y", reader.high, 0.0f );
		placed = placement_joined ( placed, moved );

		if ( target != XML_NO_NODE && ( stock::equal ( svg_name ( reader, target ), "symbol" ) || stock::equal ( svg_name ( reader, target ), "svg" ) ) ) {

			fonts::placement view;
			svg_look inner = own;

			svg_look_read ( reader, target, inner );
			svg_view ( reader, target, svg_length ( reader, node, "width", reader.wide, svg_length ( reader, target, "width", reader.wide, reader.wide ) ), svg_length ( reader, node, "height", reader.high, svg_length ( reader, target, "height", reader.high, reader.high ) ), view );
			svg_children ( reader, target, placement_joined ( placed, view ), inner, depth + 1 );

		} else if ( target != XML_NO_NODE ) {

			svg_walk ( reader, target, placed, own, depth + 1 );

		}

	} else {

		if ( stock::equal ( name, "svg" ) ) {

			fonts::placement moved;
			fonts::placement view;

			moved.dx = svg_length ( reader, node, "x", reader.wide, 0.0f );
			moved.dy = svg_length ( reader, node, "y", reader.high, 0.0f );
			svg_view ( reader, node, svg_length ( reader, node, "width", reader.wide, reader.wide ), svg_length ( reader, node, "height", reader.high, reader.high ), view );
			placed = placement_joined ( placement_joined ( placed, moved ), view );

		}

		svg_children ( reader, node, placed, own, depth + 1 );

	}

	if ( layered ) {

		item closed;
		fonts::extent box;

		if ( filter != XML_NO_NODE || mask != XML_NO_NODE )
			box = svg_parts_extent ( reader, began, seen );

		if ( filter != XML_NO_NODE ) {

			item changed;

			changed.kind = item_kind::FILTER;
			changed.effect = svg_effects_read ( reader, filter, seen );
			changed.cut = svg_parts_region ( reader, filter, "filterUnits", box, seen );
			reader.into->items.push ( stock::move ( changed ) );

		}

		if ( mask != XML_NO_NODE )
			svg_parts_mask ( reader, mask, box, seen, depth );

		closed.mix = mix;
		closed.kind = item_kind::CLOSE;
		closed.opacity = opacity;
		closed.cut = cut;
		reader.into->items.push ( stock::move ( closed ) );

	}

	reader.reach = stock::max ( reader.reach, reach );

}

int32_t ink::svg_part ( const svg_reader& reader, int32_t node, const char* name, const char* kind ) {

	stock::text value;
	int32_t found = svg_value ( reader, node, name, value ) && value.starts ( "url" ) ? svg_target ( reader, value.get ( ) ) : XML_NO_NODE;

	return found != XML_NO_NODE && stock::equal ( svg_name ( reader, found ), kind ) ? found : XML_NO_NODE;

}

bool ink::svg_shape ( const svg_reader& reader, int32_t node, path& out ) {

	const char* name = svg_name ( reader, node );
	float wide = reader.wide;
	float high = reader.high;

	if ( stock::equal ( name, "path" ) ) {

		stock::text words;

		if ( svg_value ( reader, node, "d", words ) )
			words_path ( words.get ( ), out );

		return true;

	}

	if ( stock::equal ( name, "rect" ) ) {

		float width = svg_length ( reader, node, "width", wide, 0.0f );
		float height = svg_length ( reader, node, "height", high, 0.0f );
		float round_x = svg_length ( reader, node, "rx", wide, -1.0f );
		float round_y = svg_length ( reader, node, "ry", high, -1.0f );

		round_x = round_x < 0.0f ? round_y : round_x;
		round_y = round_y < 0.0f ? round_x : round_y;

		if ( width > 0.0f && height > 0.0f )
			path_box ( out, svg_length ( reader, node, "x", wide, 0.0f ), svg_length ( reader, node, "y", high, 0.0f ), width, height, round_x, round_y );

		return true;

	}

	if ( stock::equal ( name, "circle" ) || stock::equal ( name, "ellipse" ) ) {

		float plain = svg_length ( reader, node, "r", ( wide + high ) * 0.5f, 0.0f );
		float radius_x = svg_length ( reader, node, "rx", wide, plain );
		float radius_y = svg_length ( reader, node, "ry", high, name [ 0 ] == 'e' ? radius_x : plain );

		if ( radius_x > 0.0f && radius_y > 0.0f )
			path_round ( out, svg_length ( reader, node, "cx", wide, 0.0f ), svg_length ( reader, node, "cy", high, 0.0f ), radius_x, radius_y );

		return true;

	}

	if ( stock::equal ( name, "line" ) ) {

		path_move ( out, svg_length ( reader, node, "x1", wide, 0.0f ), svg_length ( reader, node, "y1", high, 0.0f ) );
		out.shape.line ( svg_length ( reader, node, "x2", wide, 0.0f ), svg_length ( reader, node, "y2", high, 0.0f ) );

		return true;

	}

	if ( stock::equal ( name, "polyline" ) || stock::equal ( name, "polygon" ) ) {

		words_corners ( svg_attribute ( reader, node, "points" ), stock::equal ( name, "polygon" ), out );

		return true;

	}

	return false;

}

void ink::svg_draw ( svg_reader& reader, const path& line, const fonts::placement& where, const svg_look& look, float opacity ) {

	if ( line.shape.empty ( ) )
		return;

	item made;

	svg_paint ( reader, look.fill, look, line, where, made.fill );
	svg_paint ( reader, look.stroke, look, line, where, made.stroke );
	made.fill.strength = look.fill_strength * opacity;
	made.stroke.strength = look.stroke_strength * opacity;

	if ( made.fill.kind == paint_kind::NONE && made.stroke.kind == paint_kind::NONE )
		return;

	made.line = line;
	made.where = where;
	made.with = look.with;
	made.odd = look.odd;
	reader.into->items.push ( stock::move ( made ) );

}

void ink::svg_paint ( svg_reader& reader, const stock::text& words, const svg_look& look, const path& line, const fonts::placement& where, paint& out ) {

	word_reader at = words_begin ( words.get ( ) );

	if ( words_starts ( at, "url(" ) ) {

		int32_t target = svg_target ( reader, words.get ( ) );

		if ( target != XML_NO_NODE && stock::equal ( svg_name ( reader, target ), "pattern" ) && svg_parts_pattern ( reader, target, line, where, out ) )
			return;

		if ( target != XML_NO_NODE && svg_gradient ( reader, target, line, where, out ) )
			return;

		while ( at.at < at.end && *at.at != ')' )
			at.at++;

		words_take ( at, ')' );

	}

	if ( words_starts ( at, "none" ) )
		return;

	if ( words_starts ( at, "currentcolor" ) ) {

		stock::bytes_copy ( out.color, look.ink, sizeof ( out.color ) );
		out.kind = paint_kind::FLAT;

		return;

	}

	if ( words_color ( at, out.color ) )
		out.kind = paint_kind::FLAT;

}

const char* ink::svg_inherited ( const svg_reader& reader, int32_t node, const char* name ) {

	for ( int32_t i = 0; i < SVG_DEPTH_MOST && node != XML_NO_NODE; i++ ) {

		const char* found = svg_attribute ( reader, node, name );

		if ( found )
			return found;

		node = svg_linked ( reader, node );

	}

	return nullptr;

}

bool ink::svg_gradient ( svg_reader& reader, int32_t node, const path& line, const fonts::placement& where, paint& out ) {

	bool round = stock::equal ( svg_name ( reader, node ), "radialGradient" );

	if ( !round && !stock::equal ( svg_name ( reader, node ), "linearGradient" ) ) {

		svg_leave_out ( reader, "a paint that is not a gradient or a pattern" );

		return false;

	}

	svg_stops ( reader, node, out.stops );

	if ( out.stops.empty ( ) )
		return true;

	stock::bytes_copy ( out.color, out.stops.back ( ).color, sizeof ( out.color ) );

	if ( out.stops.count ( ) == 1 ) {

		out.kind = paint_kind::FLAT;

		return true;

	}

	const char* units = svg_inherited ( reader, node, "gradientUnits" );
	const char* turned = svg_inherited ( reader, node, "gradientTransform" );
	const char* spread = svg_inherited ( reader, node, "spreadMethod" );
	bool plain = units && stock::equal ( units, "userSpaceOnUse" );
	const char* names [ 5 ] = { round ? "cx" : "x1", round ? "cy" : "y1", round ? "fx" : "x2", round ? "fy" : "y2", "r" };
	float values [ 5 ] = { round ? 0.5f : 0.0f, round ? 0.5f : 0.0f, round ? 0.5f : 1.0f, round ? 0.5f : 0.0f, 0.5f };
	const float wholes [ 5 ] = { reader.wide, reader.high, reader.wide, reader.high, ( reader.wide + reader.high ) * 0.5f };
	fonts::placement space = where;
	fonts::placement given;

	for ( int32_t i = 0; i < 5; i++ ) {

		const char* letters = svg_inherited ( reader, node, names [ i ] );
		word_reader words = words_begin ( letters );

		values [ i ] *= plain ? wholes [ i ] : 1.0f;

		if ( letters )
			words_length ( words, plain ? wholes [ i ] : 1.0f, values [ i ] );
		else if ( round && ( i == 2 || i == 3 ) )
			values [ i ] = values [ i - 2 ];

	}

	if ( !plain ) {

		fonts::extent box = fonts::outline_extent ( line.shape );

		if ( !( box.x_most > box.x_least ) || !( box.y_most > box.y_least ) ) {

			out.kind = paint_kind::FLAT;

			return true;

		}

		space = placement_joined ( space, { box.x_most - box.x_least, 0.0f, 0.0f, box.y_most - box.y_least, box.x_least, box.y_least } );

	}

	if ( turned && words_transform ( turned, given ) )
		space = placement_joined ( space, given );

	out.spread = spread && stock::equal ( spread, "reflect" ) ? paint_spread::MIRROR : spread && stock::equal ( spread, "repeat" ) ? paint_spread::REPEAT : paint_spread::HOLD;
	out.kind = paint_kind::FLAT;

	if ( !placement_back ( space, out.back ) )
		return true;

	if ( !round ) {

		out.from = { values [ 0 ], values [ 1 ] };
		out.to = { values [ 2 ], values [ 3 ] };
		out.kind = paint_kind::LINE;

		return true;

	}

	float off_x = values [ 2 ] - values [ 0 ];
	float off_y = values [ 3 ] - values [ 1 ];
	float off = stock::sqrt ( off_x * off_x + off_y * off_y );
	float inside = off > values [ 4 ] * 0.99f && off > 0.0f ? values [ 4 ] * 0.99f / off : 1.0f;

	if ( !( values [ 4 ] > 0.0f ) )
		return true;

	out.from = { values [ 0 ] + off_x * inside, values [ 1 ] + off_y * inside };
	out.to = { values [ 0 ], values [ 1 ] };
	out.radius = values [ 4 ];
	out.kind = paint_kind::ROUND;

	return true;

}

void ink::svg_stops ( svg_reader& reader, int32_t node, stock::list < paint_stop >& out ) {

	for ( int32_t i = 0; i < SVG_DEPTH_MOST && node != XML_NO_NODE && out.empty ( ); i++ ) {

		for ( int32_t at = reader.page.nodes [ node ].first; at != XML_NO_NODE; at = reader.page.nodes [ at ].next ) {

			if ( !stock::equal ( svg_name ( reader, at ), "stop" ) )
				continue;

			paint_stop made;
			stock::text value;

			made.at = words_share ( svg_attribute ( reader, at, "offset" ), 0.0f );

			if ( !out.empty ( ) )
				made.at = stock::max ( made.at, out.back ( ).at );

			if ( svg_value ( reader, at, "stop-color", value ) ) {

				word_reader words = words_begin ( value.get ( ) );

				words_color ( words, made.color );

			}

			if ( svg_value ( reader, at, "stop-opacity", value ) )
				made.color [ 3 ] *= words_share ( value.get ( ), 1.0f );

			out.push ( made );

		}

		node = svg_linked ( reader, node );

	}

}

int32_t ink::svg_cut ( svg_reader& reader, const stock::text& link, const path* line, const fonts::placement& where ) {

	int32_t node = svg_target ( reader, link.get ( ) );

	if ( node == XML_NO_NODE || !stock::equal ( svg_name ( reader, node ), "clipPath" ) ) {

		svg_leave_out ( reader, "a clip that is not a path in the file" );

		return -1;

	}

	const char* units = svg_attribute ( reader, node, "clipPathUnits" );
	const char* turned = svg_attribute ( reader, node, "transform" );
	fonts::placement space = where;
	fonts::placement given;
	cutout made;

	if ( units && stock::equal ( units, "objectBoundingBox" ) ) {

		if ( !line ) {

			svg_leave_out ( reader, "a clip measured by a group" );

			return -1;

		}

		fonts::extent box = fonts::outline_extent ( line->shape );

		space = placement_joined ( space, { box.x_most - box.x_least, 0.0f, 0.0f, box.y_most - box.y_least, box.x_least, box.y_least } );

	}

	if ( turned && words_transform ( turned, given ) )
		space = placement_joined ( space, given );

	svg_cut_shapes ( reader, node, space, false, made, 0 );
	reader.into->cuts.push ( stock::move ( made ) );

	return reader.into->cuts.count ( ) - 1;

}

void ink::svg_cut_shapes ( svg_reader& reader, int32_t node, const fonts::placement& where, bool odd, cutout& into, int32_t depth ) {

	for ( int32_t at = reader.page.nodes [ node ].first; at != XML_NO_NODE && depth < SVG_DEPTH_MOST && into.shapes.count ( ) < SVG_ITEMS_MOST; at = reader.page.nodes [ at ].next ) {

		if ( reader.page.nodes [ at ].kind != stock::xml_kind::ELEMENT )
			continue;

		cut_shape made;
		stock::text value;
		fonts::placement turned;
		int32_t from = at;

		made.where = where;
		made.odd = svg_value ( reader, at, "clip-rule", value ) ? value == "evenodd" : odd;

		if ( svg_value ( reader, at, "transform", value ) && words_transform ( value.get ( ), turned ) )
			made.where = placement_joined ( where, turned );

		if ( stock::equal ( svg_name ( reader, at ), "use" ) ) {

			fonts::placement moved;

			moved.dx = svg_length ( reader, at, "x", reader.wide, 0.0f );
			moved.dy = svg_length ( reader, at, "y", reader.high, 0.0f );
			made.where = placement_joined ( made.where, moved );
			from = svg_linked ( reader, at );

			if ( from != XML_NO_NODE && svg_value ( reader, from, "transform", value ) && words_transform ( value.get ( ), turned ) )
				made.where = placement_joined ( made.where, turned );

		}

		if ( from != XML_NO_NODE && svg_shape ( reader, from, made.line ) )
			into.shapes.push ( stock::move ( made ) );

	}

}