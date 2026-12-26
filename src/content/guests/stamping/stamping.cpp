#include "content/guests/stamping/stamping.h"
#include "image/decoding/decoding.h"
#include "os/files/files/files.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

const content::guest_plate& content::stamping_plate ( guest_company& company, int32_t file ) {

	const guest_plate* found = company.plates.find ( file );

	if ( found )
		return *found;

	guest_plate made;
	image::picture picture;
	stock::list < uint8_t > bytes;
	stock::text why;
	sheet marks;
	const stock::text& path = company.census.files [ file ].path;

	if ( os::file_load ( path, bytes ) == os::file_error::NONE && image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, picture, why ) ) {

		made.width = picture.width;
		made.height = picture.height;
		made.fine = picture.width > 0 && picture.height > 0;

	}

	made.whole.size [ 0 ] = made.width;
	made.whole.size [ 1 ] = made.height;

	if ( casting_marks ( path, marks ) )
		stamping_marks ( marks, made );

	company.plates.set ( file, made );

	return *company.plates.find ( file );

}

void content::stamping_marks ( const sheet& from, guest_plate& out ) {

	int32_t top = sheets_child ( from, from.pages [ 0 ].root, "TextureImporter" );
	int32_t list = sheets_under ( from, top, "spriteSheet", "sprites" );
	int32_t names = sheets_child ( from, top, "fileIDToRecycleName" );

	out.pixels = sheets_real ( from, sheets_child ( from, top, "spritePixelsToUnits" ), 100.0 );
	out.pixels = out.pixels > 0.0 ? out.pixels : 100.0;
	out.smooth = sheets_whole ( from, sheets_under ( from, top, "textureSettings", "filterMode" ), 1 ) != 0;
	stamping_pivot ( from, top, "spritePivot", out.whole );
	stamping_border ( from, sheets_child ( from, top, "spriteBorder" ), out.whole );
	stamping_shape ( from, sheets_under ( from, top, "spriteSheet", "physicsShape" ), out.whole );

	if ( sheets_whole ( from, sheets_child ( from, top, "spriteMode" ), 1 ) != 2 )
		return;

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next )
		stamping_cut ( from, at, out.stamps.emplace ( ) );

	for ( int32_t at = names < 0 ? SHEETS_NONE : from.nodes [ names ].first; at >= 0; at = from.nodes [ at ].next ) {

		stock::text id = sheets_key ( from, at );
		stock::text name = sheets_text ( from, at );

		for ( guest_stamp& one : out.stamps )
			if ( one.id == 0 && one.name == name )
				stock::scan_number ( id.get ( ), id.size ( ), one.id );

	}

}

void content::stamping_cut ( const sheet& from, int32_t node, guest_stamp& out ) {

	const char* names [ 4 ] = { "x", "y", "width", "height" };
	double values [ 4 ] = { };

	for ( int32_t i = 0; i < 4; i++ )
		values [ i ] = stock::clamp ( stock::round ( sheets_real ( from, sheets_under ( from, node, "rect", names [ i ] ), 0.0 ) ), 0.0, 1000000.0 );

	out.name = sheets_text ( from, sheets_child ( from, node, "name" ) );
	out.id = sheets_whole ( from, sheets_child ( from, node, "internalID" ), 0 );
	out.from [ 0 ] = static_cast < int32_t > ( values [ 0 ] );
	out.from [ 1 ] = static_cast < int32_t > ( values [ 1 ] );
	out.size [ 0 ] = static_cast < int32_t > ( values [ 2 ] );
	out.size [ 1 ] = static_cast < int32_t > ( values [ 3 ] );
	stamping_pivot ( from, node, "pivot", out );
	stamping_border ( from, sheets_child ( from, node, "border" ), out );
	stamping_shape ( from, sheets_child ( from, node, "physicsShape" ), out );

}

void content::stamping_pivot ( const sheet& from, int32_t node, const char* pivot, guest_stamp& out ) {

	const double across [ STAMPING_CUSTOM ] = { 0.5, 0.0, 0.5, 1.0, 0.0, 1.0, 0.0, 0.5, 1.0 };
	const double up [ STAMPING_CUSTOM ] = { 0.5, 1.0, 1.0, 1.0, 0.5, 0.5, 0.0, 0.0, 0.0 };
	int64_t way = sheets_whole ( from, sheets_child ( from, node, "alignment" ), 0 );

	if ( way >= 0 && way < STAMPING_CUSTOM ) {

		out.pivot [ 0 ] = across [ way ];
		out.pivot [ 1 ] = up [ way ];

		return;

	}

	out.pivot [ 0 ] = sheets_real ( from, sheets_under ( from, node, pivot, "x" ), 0.5 );
	out.pivot [ 1 ] = sheets_real ( from, sheets_under ( from, node, pivot, "y" ), 0.5 );

}

void content::stamping_border ( const sheet& from, int32_t node, guest_stamp& out ) {

	const char* names [ 4 ] = { "x", "y", "z", "w" };

	for ( int32_t i = 0; i < 4; i++ )
		out.border [ i ] = stock::max ( sheets_real ( from, sheets_child ( from, node, names [ i ] ), 0.0 ), 0.0 );

}

void content::stamping_shape ( const sheet& from, int32_t node, guest_stamp& out ) {

	int32_t line = node < 0 ? SHEETS_NONE : from.nodes [ node ].first;

	if ( line < 0 || from.nodes [ line ].next >= 0 )
		return;

	for ( int32_t at = from.nodes [ line ].first; at >= 0 && out.shape.count ( ) < STAMPING_CORNERS; at = from.nodes [ at ].next )
		out.shape.push ( { static_cast < float > ( sheets_real ( from, sheets_child ( from, at, "x" ), 0.0 ) ), static_cast < float > ( sheets_real ( from, sheets_child ( from, at, "y" ), 0.0 ) ) } );

}

bool content::stamping_fits ( const guest_plate& plate, const guest_stamp* stamp ) {

	return plate.fine && stamp && stamp->size [ 0 ] >= 1 && stamp->size [ 1 ] >= 1 && stamp->from [ 0 ] + stamp->size [ 0 ] <= plate.width && stamp->from [ 1 ] + stamp->size [ 1 ] <= plate.height;

}

const content::guest_stamp* content::stamping_find ( const guest_plate& in, int64_t id ) {

	for ( const guest_stamp& one : in.stamps )
		if ( one.id == id && id != 0 )
			return &one;

	return in.stamps.empty ( ) || id == STAMPING_WHOLE ? &in.whole : nullptr;

}

stock::text content::stamping_part ( const guest_plate& plate, const guest_stamp& stamp ) {

	if ( stamp.from [ 0 ] == 0 && stamp.from [ 1 ] == 0 && stamp.size [ 0 ] == plate.width && stamp.size [ 1 ] == plate.height )
		return stock::text ( );

	return stock::writer ( ).add ( "#rect=" ).number ( stamp.from [ 0 ] ).letter ( ',' ).number ( plate.height - stamp.from [ 1 ] - stamp.size [ 1 ] ).letter ( ',' ).number ( stamp.size [ 0 ] ).letter ( ',' ).number ( stamp.size [ 1 ] ).take ( );

}

void content::stamping_put ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	guest_link link = casting_points ( turn.cast, part, "m_Sprite" );
	const int32_t* file = turn.company.census.known.find ( link.id );
	int64_t drawn = casting_whole ( part, "m_DrawMode", nullptr, 0 );

	if ( !file || turn.company.census.files [ *file ].asset != asset_kind::PICTURE ) {

		turning_left ( turn.tally, stock::text ( "sprites without a picture" ) );
		return;

	}

	const guest_plate& plate = stamping_plate ( turn.company, *file );
	const guest_stamp* stamp = stamping_find ( plate, link.file );

	if ( !stamping_fits ( plate, stamp ) ) {

		turning_left ( turn.tally, stock::text ( plate.fine ? "sprites that are not in their sheet any more" : "sprites with a picture Lathe cannot read" ) );
		return;

	}

	const char* kind = turn.flat ? "sprite_2d" : "sprite_3d";
	const double color [ 4 ] = { casting_real ( part, "m_Color", "r", 1.0 ), casting_real ( part, "m_Color", "g", 1.0 ), casting_real ( part, "m_Color", "b", 1.0 ), casting_real ( part, "m_Color", "a", 1.0 ) };
	const double art [ 2 ] = { stamp->size [ 0 ] / plate.pixels, stamp->size [ 1 ] / plate.pixels };
	double size [ 2 ] = { art [ 0 ], art [ 1 ] };
	double pivot [ 2 ] = { stamp->pivot [ 0 ], stamp->pivot [ 1 ] };
	bool flips [ 2 ] = { casting_whole ( part, "m_FlipX", nullptr, 0 ) != 0, casting_whole ( part, "m_FlipY", nullptr, 0 ) != 0 };

	for ( int32_t i = 0; i < 2; i++ ) {

		size [ i ] = drawn != 0 ? casting_real ( part, "m_Size", i == 0 ? "x" : "y", art [ i ] ) : art [ i ];
		flips [ i ] = flips [ i ] != ( i == 0 && turn.mirrored );
		pivot [ i ] = flips [ i ] ? 1.0 - pivot [ i ] : pivot [ i ];

	}

	turning_words ( turn, key, turning_name ( kind, "picture" ).get ( ), stock::writer ( ).add ( turn.prefix ).add ( turn.company.census.files [ *file ].relative ).add ( stamping_part ( plate, *stamp ) ).take ( ) );
	turning_numbers ( turn, key, turning_name ( kind, "color" ).get ( ), color, 4 );
	turning_numbers ( turn, key, turning_name ( kind, "size" ).get ( ), size, 2 );
	turning_numbers ( turn, key, turning_name ( kind, "pivot" ).get ( ), pivot, 2 );
	turning_truth ( turn, key, turning_name ( kind, "smooth" ).get ( ), plate.smooth );

	if ( !turn.flat ) {

		if ( flips [ 0 ] || flips [ 1 ] )
			turning_left ( turn.tally, stock::text ( "flips of sprites in a 3D scene" ) );

		if ( drawn != 0 )
			turning_left ( turn.tally, stock::text ( "fixed edges of sprites in a 3D scene" ) );

		return;

	}

	if ( flips [ 0 ] )
		turning_truth ( turn, key, "sprite_2d.flip_x", true );

	if ( flips [ 1 ] )
		turning_truth ( turn, key, "sprite_2d.flip_y", true );

	if ( drawn == 0 )
		return;

	double cut [ 4 ] = { };

	for ( int32_t i = 0; i < 4; i++ )
		cut [ i ] = stock::min ( stamp->border [ i ] / stamp->size [ i % 2 ], 1.0 );

	if ( flips [ 0 ] )
		stock::swap ( cut [ 0 ], cut [ 2 ] );

	if ( flips [ 1 ] )
		stock::swap ( cut [ 1 ], cut [ 3 ] );

	turning_numbers ( turn, key, "stretch_2d.cut", cut, 4 );
	turning_numbers ( turn, key, "stretch_2d.art", art, 2 );
	turning_number ( turn, key, "stretch_2d.fill", drawn == 2 ? 1.0 : 0.0 );

}

void content::stamping_order ( guest_turn& turn, const guest_stand& stand, uint64_t key ) {

	const guest_part* group = nullptr;
	const guest_part* drawn = nullptr;

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];

		if ( !part.from || casting_whole ( part, "m_Enabled", nullptr, 1 ) == 0 )
			continue;

		stock::text kind = sheets_key ( *part.from, part.node );

		group = kind == "SortingGroup" ? &part : group;
		drawn = kind == "SpriteRenderer" || kind == "TilemapRenderer" ? &part : drawn;

	}

	const guest_part* from = group ? group : drawn;

	if ( !turn.flat || !from )
		return;

	int64_t order = stock::clamp < int64_t > ( casting_whole ( *from, "m_SortingLayer", nullptr, 0 ), -16000, 16000 ) * STAMPING_LAYER + casting_whole ( *from, "m_SortingOrder", nullptr, 0 );

	if ( order != turn.order || group )
		turning_number ( turn, key, "order_2d.layer", static_cast < double > ( order - turn.order ) );

	if ( group )
		turning_truth ( turn, key, "order_2d.together", true );

	turn.order = group ? 0 : order;

}