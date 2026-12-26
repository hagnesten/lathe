#include "content/guests/landing/landing.h"
#include "content/guests/coating/coating.h"
#include "image/png/png.h"
#include "models/lands/measures/measures.h"
#include "models/lands/plans/plans.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/codecs/hex/hex.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::landing_known ( const guest_part& part ) {

	return part.type == LANDING_KIND || part.type == LANDING_SOLID;

}

void content::landing_put ( guest_turn& turn, const guest_stand& stand, uint64_t key ) {

	const guest_part* drawn = nullptr;
	const guest_part* solid = nullptr;
	sheet* held = nullptr;
	stock::text why;

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];

		if ( !landing_known ( part ) || casting_whole ( part, "m_Enabled", nullptr, 1 ) == 0 )
			continue;

		if ( part.type == LANDING_KIND )
			drawn = &part;
		else
			solid = &part;

	}

	if ( !drawn && !solid )
		return;

	guest_link data = casting_points ( turn.cast, drawn ? *drawn : *solid, "m_TerrainData" );
	const int32_t* file = turn.company.census.known.find ( data.id );

	if ( !file || !casting_sheet ( turn.company, turn.company.census.files [ *file ], held, why ) ) {

		turning_left ( turn.tally, stock::text ( "terrain whose file is not in the project or cannot be read" ) );
		return;

	}

	const guest_file& from = turn.company.census.files [ *file ];
	guest_land in = { .turn = turn, .held = *held };

	for ( const sheet_page& page : held->pages )
		if ( page.type == LANDING_HEIGHTS && ( page.id == data.file || in.root < 0 ) )
			in.root = held->nodes [ page.root ].first;

	in.place = stock::text ( from.relative.get ( ), from.relative.size ( ) - stock::path_extension ( from.relative ).size ( ) - 1 );

	if ( !landing_ground ( in, why ) ) {

		turning_left ( turn.tally, stock::writer ( ).add ( "terrain that cannot be read: " ).add ( why ).take ( ) );
		return;

	}

	landing_coats ( in );
	landing_weights ( in );
	landing_pick ( in );
	landing_files ( in, !turn.company.lands.has ( *file ) );
	turn.company.lands.add ( *file );

	stock::text path = stock::writer ( ).add ( turn.prefix ).add ( in.place ).take ( );
	uint64_t ground = turning_key ( turn, static_cast < int64_t > ( key ), LANDING_KEY_GROUND );
	const double middle [ 3 ] = { in.size [ 0 ] * 0.5, 0.0, in.size [ 2 ] * -0.5 };
	int32_t tiles [ 2 ];

	turning_entity ( turn, ground, stock::text ( "Ground" ), key, stand.kids.count ( ) );
	turning_numbers ( turn, ground, "position.value", middle, 3 );

	if ( solid ) {

		turning_number ( turn, ground, "collider_3d.shape", 8.0 );
		turning_words ( turn, ground, "heights_3d.picture", stock::writer ( ).add ( path ).add ( ".png" ).take ( ) );
		turning_numbers ( turn, ground, "heights_3d.size", in.size, 3 );

	}

	landing_tiles ( in, tiles );

	for ( int32_t i = 0; drawn && casting_whole ( *drawn, "m_DrawHeightmap", nullptr, 1 ) != 0 && i < tiles [ 0 ] * tiles [ 1 ]; i++ ) {

		uint64_t tile = turning_key ( turn, static_cast < int64_t > ( key ), LANDING_KEY_TILE + i );
		int32_t column = i % tiles [ 0 ];
		int32_t row = i / tiles [ 0 ];

		turning_entity ( turn, tile, stock::writer ( ).add ( "Tile " ).number ( column ).letter ( ' ' ).number ( row ).take ( ), ground, i );
		turning_words ( turn, tile, "model_3d.path", models::lands_tile ( stock::writer ( ).add ( path ).add ( LAND_ENDING ).take ( ), column, row ) );

		if ( in.shown [ 0 ] >= 0 )
			turning_words ( turn, tile, "material_3d.file", stock::writer ( ).add ( path ).add ( MATERIAL_ENDING ).take ( ) );

	}

	if ( drawn && casting_whole ( *drawn, "m_DrawTreesAndFoliage", nullptr, 1 ) != 0 )
		landing_trees ( in, key );

}

bool content::landing_ground ( guest_land& in, stock::text& why ) {

	int32_t map = sheets_child ( in.held, in.root, "m_Heightmap" );
	const char* axes [ 3 ] = { "x", "y", "z" };
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > clear;
	stock::list < float > heights;

	if ( map < 0 || !landing_bytes ( in.held, sheets_child ( in.held, map, "m_Heights" ), bytes ) ) {

		why = stock::text ( "it holds no heights" );

		return false;

	}

	in.side = 1;

	while ( in.side <= LANDING_SIDE_MOST && in.side * in.side < bytes.count ( ) / 2 )
		in.side++;

	if ( in.side < 2 || in.side > LANDING_SIDE_MOST || in.side * in.side * 2 != bytes.count ( ) ) {

		why = stock::text ( "its heights are no square" );

		return false;

	}

	for ( int32_t i = 0; i < 3; i++ ) {

		in.size [ i ] = landing_axis ( in.held, map, "m_Scale", axes [ i ], 1.0 ) * ( i == 1 ? 1.0 : in.side - 1 );

		if ( !( in.size [ i ] >= ( i == 1 ? 0.0 : LAND_SIZE_LEAST ) && in.size [ i ] <= LAND_SIZE_MOST ) ) {

			why = stock::text ( "its size is no size" );

			return false;

		}

	}

	heights.reserve ( in.side * in.side );

	for ( int32_t y = in.side - 1; y >= 0; y-- )
		for ( int32_t x = 0; x < in.side; x++ )
			heights.push ( stock::clamp ( static_cast < float > ( static_cast < int16_t > ( stock::read_le16 ( bytes.data ( ) + ( y * in.side + x ) * 2 ) ) ) / LANDING_TALLEST, 0.0f, 1.0f ) );

	const int32_t sides [ 2 ] = { in.side, in.side };

	models::surveys_take ( in.ground, sides, heights, clear );
	landing_holes ( in, clear );

	return true;

}

void content::landing_holes ( guest_land& in, stock::list < uint8_t >& clear ) {

	stock::list < uint8_t > whole;
	stock::list < float > heights;
	int32_t cells = in.side - 1;
	bool any = false;

	if ( in.side > LANDING_DOUBLE_MOST || !landing_bytes ( in.held, sheets_under ( in.held, in.root, "m_Heightmap", "m_Holes" ), whole ) || whole.count ( ) != cells * cells ) {

		if ( whole.find ( 0 ) >= 0 )
			turning_left ( in.turn.tally, stock::text ( "holes of a terrain with more than 2049 heights a side" ) );

		return;

	}

	for ( uint8_t one : whole )
		any = any || one == 0;

	if ( !any )
		return;

	const int32_t sides [ 2 ] = { cells * 2 + 1, cells * 2 + 1 };

	heights.reserve ( sides [ 0 ] * sides [ 1 ] );
	clear.reserve ( sides [ 0 ] * sides [ 1 ] );

	for ( int32_t y = 0; y < sides [ 1 ]; y++ ) {

		for ( int32_t x = 0; x < sides [ 0 ]; x++ ) {

			heights.push ( models::surveys_height ( in.ground, static_cast < float > ( x ) * 0.5f, static_cast < float > ( y ) * 0.5f ) );
			clear.push ( ( x & 1 ) && ( y & 1 ) && whole [ ( cells - 1 - y / 2 ) * cells + x / 2 ] == 0 ? 1 : 0 );

		}

	}

	models::surveys_take ( in.ground, sides, heights, clear );

}

void content::landing_coats ( guest_land& in ) {

	int32_t splats = sheets_child ( in.held, in.root, "m_SplatDatabase" );
	int32_t list = sheets_child ( in.held, splats, "m_TerrainLayers" );
	bool older = list < 0;

	if ( older )
		list = sheets_child ( in.held, splats, "m_Splats" );

	for ( int32_t at = list < 0 ? SHEETS_NONE : in.held.nodes [ list ].first; at >= 0 && in.coats.count ( ) < LANDING_COATS_MOST; at = in.held.nodes [ at ].next ) {

		guest_layer_coat made;

		if ( older ) {

			made.picture = casting_link ( in.held, sheets_child ( in.held, at, "texture" ) );
			made.bumps = casting_link ( in.held, sheets_child ( in.held, at, "normalMap" ) );
			made.metal = landing_axis ( in.held, at, "specularMetallic", "w", 0.0 );
			made.smooth = sheets_real ( in.held, sheets_child ( in.held, at, "smoothness" ), 0.0 );

			for ( int32_t k = 0; k < 2; k++ ) {

				made.wide [ k ] = landing_axis ( in.held, at, "tileSize", k == 0 ? "x" : "y", 1.0 );
				made.offset [ k ] = landing_axis ( in.held, at, "tileOffset", k == 0 ? "x" : "y", 0.0 );

			}

		} else if ( !landing_coat ( in, casting_link ( in.held, at ), made ) ) {

			turning_left ( in.turn.tally, stock::text ( "terrain layers that are not in the project" ) );

		}

		in.coats.push ( made );

	}

}

bool content::landing_coat ( guest_land& in, const guest_link& link, guest_layer_coat& out ) {

	const guest_file* file = census_find ( in.turn.company.census, link.id );
	sheet* held = nullptr;
	stock::text why;

	if ( !file || !casting_sheet ( in.turn.company, *file, held, why ) || held->pages.empty ( ) )
		return false;

	const char* channels [ 3 ] = { "x", "y", "z" };
	int32_t root = held->nodes [ held->pages [ 0 ].root ].first;

	for ( const sheet_page& page : held->pages )
		if ( page.id == link.file )
			root = held->nodes [ page.root ].first;

	out.picture = casting_link ( *held, sheets_child ( *held, root, "m_DiffuseTexture" ) );
	out.bumps = casting_link ( *held, sheets_child ( *held, root, "m_NormalMapTexture" ) );
	out.bump = sheets_real ( *held, sheets_child ( *held, root, "m_NormalScale" ), 1.0 );
	out.metal = sheets_real ( *held, sheets_child ( *held, root, "m_Metallic" ), 0.0 );
	out.smooth = sheets_real ( *held, sheets_child ( *held, root, "m_Smoothness" ), 0.0 );

	for ( int32_t k = 0; k < 2; k++ ) {

		out.wide [ k ] = landing_axis ( *held, root, "m_TileSize", channels [ k ], 1.0 );
		out.offset [ k ] = landing_axis ( *held, root, "m_TileOffset", channels [ k ], 0.0 );

	}

	for ( int32_t k = 0; k < 3; k++ )
		out.tint [ k ] = landing_axis ( *held, root, "m_DiffuseRemapMax", channels [ k ], 1.0 );

	if ( casting_link ( *held, sheets_child ( *held, root, "m_MaskMapTexture" ) ).file != 0 )
		turning_count ( in.turn.tally.plainer, stock::text ( "mask pictures of terrain layers" ) );

	return true;

}

void content::landing_weights ( guest_land& in ) {

	int32_t list = sheets_under ( in.held, in.root, "m_SplatDatabase", "m_AlphaTextures" );
	int32_t first = 0;

	for ( int32_t at = list < 0 ? SHEETS_NONE : in.held.nodes [ list ].first; at >= 0 && first < in.coats.count ( ); at = in.held.nodes [ at ].next, first += LANDING_CHANNELS ) {

		image::picture& made = in.weights.emplace ( );

		if ( !landing_pixels ( in, casting_link ( in.held, at ).file, made ) || made.width != in.weights [ 0 ].width || made.height != in.weights [ 0 ].height ) {

			turning_left ( in.turn.tally, stock::text ( "terrain whose painted layers cannot be read" ) );
			in.weights.clear ( );

			return;

		}

		for ( int32_t y = 0; y < made.height; y++ )
			for ( int32_t x = 0; x < made.width; x++ )
				for ( int32_t k = 0; k < LANDING_CHANNELS && first + k < in.coats.count ( ); k++ )
					in.coats [ first + k ].weight += made.row ( y ) [ x * LANDING_CHANNELS + k ];

	}

}

bool content::landing_pixels ( const guest_land& in, int64_t id, image::picture& out ) {

	for ( const sheet_page& page : in.held.pages ) {

		if ( page.type != LANDING_PICTURE || page.id != id )
			continue;

		int32_t root = in.held.nodes [ page.root ].first;
		int64_t wide = sheets_whole ( in.held, sheets_child ( in.held, root, "m_Width" ), 0 );
		int64_t high = sheets_whole ( in.held, sheets_child ( in.held, root, "m_Height" ), 0 );
		int64_t form = sheets_whole ( in.held, sheets_child ( in.held, root, "m_TextureFormat" ), 0 );
		int32_t data = sheets_child ( in.held, root, "_typelessdata" );
		stock::list < uint8_t > bytes;

		if ( data < 0 )
			data = sheets_child ( in.held, root, "image data" );

		if ( wide < 1 || high < 1 || wide > LANDING_SIDE_MOST || high > LANDING_SIDE_MOST || ( form != LANDING_RGBA && form != LANDING_ARGB ) || !landing_bytes ( in.held, data, bytes ) || bytes.count ( ) < wide * high * LANDING_CHANNELS || !out.create ( static_cast < int32_t > ( wide ), static_cast < int32_t > ( high ), image::layout::RGBA8 ) )
			return false;

		for ( int32_t y = 0; y < out.height; y++ ) {

			const uint8_t* from = bytes.data ( ) + ( high - 1 - y ) * wide * LANDING_CHANNELS;

			for ( int32_t i = 0; i < out.width * LANDING_CHANNELS; i++ )
				out.row ( y ) [ i ] = from [ form == LANDING_ARGB ? ( i & ~3 ) + ( ( i + 1 ) & 3 ) : i ];

		}

		return true;

	}

	return false;

}

void content::landing_pick ( guest_land& in ) {

	int32_t used = 0;

	for ( const guest_layer_coat& one : in.coats )
		used += one.weight > 0.0 ? 1 : 0;

	for ( int32_t i = 0; i < LANDING_SHOWN; i++ )
		for ( int32_t k = 0; k < in.coats.count ( ); k++ )
			if ( ( i == 0 || in.coats [ k ].weight > 0.0 ) && ( i < 1 || in.shown [ 0 ] != k ) && ( i < 2 || in.shown [ 1 ] != k ) && ( i < 3 || in.shown [ 2 ] != k ) && ( in.shown [ i ] < 0 || in.coats [ k ].weight > in.coats [ in.shown [ i ] ].weight ) )
				in.shown [ i ] = k;

	for ( int32_t i = LANDING_SHOWN; i < used; i++ )
		turning_left ( in.turn.tally, stock::text ( "terrain layers past the four that cover most" ) );

}

float content::landing_weight ( const guest_land& in, int32_t coat, float across, float down ) {

	const image::picture& from = in.weights [ coat / LANDING_CHANNELS ];
	int32_t x = static_cast < int32_t > ( across );
	int32_t y = static_cast < int32_t > ( down );
	int32_t channel = coat % LANDING_CHANNELS;
	int32_t left = x * LANDING_CHANNELS + channel;
	int32_t right = stock::min ( x + 1, from.width - 1 ) * LANDING_CHANNELS + channel;
	const uint8_t* top = from.row ( y );
	const uint8_t* low = from.row ( stock::min ( y + 1, from.height - 1 ) );
	float between = across - static_cast < float > ( x );

	return stock::lerp ( stock::lerp ( static_cast < float > ( top [ left ] ), static_cast < float > ( top [ right ] ), between ), stock::lerp ( static_cast < float > ( low [ left ] ), static_cast < float > ( low [ right ] ), between ), down - static_cast < float > ( y ) );

}

void content::landing_mask ( const guest_land& in, stock::list < uint8_t >& out ) {

	image::picture made;

	if ( in.weights.empty ( ) )
		return;

	int32_t wide = in.weights [ 0 ].width;
	int32_t high = in.weights [ 0 ].height;
	int32_t times = stock::max ( LANDING_MASK_MOST / stock::max ( wide, high ), 1 );

	if ( !made.create ( wide * times, high * times, image::layout::RGB8 ) )
		return;

	made.srgb = false;

	for ( int32_t y = 0; y < made.height; y++ ) {

		for ( int32_t x = 0; x < made.width; x++ ) {

			float share [ LANDING_SHOWN ] = { };
			float across = ( static_cast < float > ( x ) + 0.5f ) / static_cast < float > ( made.width ) * static_cast < float > ( wide - 1 );
			float down = ( static_cast < float > ( y ) + 0.5f ) / static_cast < float > ( made.height ) * static_cast < float > ( high - 1 );
			float left = 0.0f;

			for ( int32_t i = 0; i < LANDING_SHOWN; i++ ) {

				if ( in.shown [ i ] >= 0 )
					share [ i ] = landing_weight ( in, in.shown [ i ], across, down );

				left += share [ i ];

			}

			for ( int32_t i = LANDING_SHOWN - 1; i > 0; i-- ) {

				made.row ( y ) [ x * 3 + i - 1 ] = static_cast < uint8_t > ( left > 0.0f ? share [ i ] / left * 255.0f + 0.5f : 0.0f );
				left -= share [ i ];

			}

		}

	}

	image::png_write ( made, out );

}

void content::landing_files ( guest_land& in, bool fresh ) {

	stock::list < uint8_t > bytes;
	stock::text why;
	models::land_plan plan;
	models::material whole;

	if ( !fresh )
		return;

	if ( models::measures_write ( in.ground, stock::text ( "a.png" ), bytes, why ) )
		landing_side ( in, ".png", bytes.data ( ), bytes.count ( ) );

	plan.heights = stock::writer ( ).add ( stock::path_name ( in.place ) ).add ( ".png" ).take ( );
	plan.detail = stock::max ( static_cast < float > ( in.size [ 1 ] ) * LANDING_DETAIL, LANDING_DETAIL_LEAST );
	landing_tiles ( in, plan.tiles );

	for ( int32_t i = 0; i < 3; i++ )
		plan.size [ i ] = static_cast < float > ( in.size [ i ] );

	stock::text letters = models::lands_write ( plan );

	landing_side ( in, LAND_ENDING, reinterpret_cast < const uint8_t* > ( letters.get ( ) ), letters.size ( ) );

	if ( in.shown [ 0 ] < 0 )
		return;

	landing_material ( in, in.coats [ in.shown [ 0 ] ], whole );
	bytes.clear ( );

	if ( in.shown [ 1 ] >= 0 )
		landing_mask ( in, bytes );

	if ( !bytes.empty ( ) ) {

		int32_t mask = models::material_field_find ( "layers" );

		landing_side ( in, "_layers.png", bytes.data ( ), bytes.count ( ) );
		models::material_path ( whole, models::material_fields [ mask ] ) = stock::writer ( ).add ( in.turn.prefix ).add ( in.place ).add ( "_layers.png" ).take ( );
		whole.set |= 1ull << mask;

	}

	for ( int32_t i = 1; !bytes.empty ( ) && i < LANDING_SHOWN && in.shown [ i ] >= 0; i++ ) {

		models::material layer;
		stock::text ending = stock::writer ( ).add ( "_layer" ).number ( i ).add ( MATERIAL_ENDING ).take ( );

		landing_material ( in, in.coats [ in.shown [ i ] ], layer );
		letters = models::material_text ( layer );
		landing_side ( in, ending.get ( ), reinterpret_cast < const uint8_t* > ( letters.get ( ) ), letters.size ( ) );
		whole.layers [ i - 1 ] = stock::writer ( ).add ( in.turn.prefix ).add ( in.place ).add ( ending ).take ( );
		whole.set |= 1ull << models::material_field_find ( stock::writer ( ).add ( "layer" ).number ( i ).get ( ) );

	}

	letters = models::material_text ( whole );
	landing_side ( in, MATERIAL_ENDING, reinterpret_cast < const uint8_t* > ( letters.get ( ) ), letters.size ( ) );

}

void content::landing_material ( const guest_land& in, const guest_layer_coat& coat, models::material& out ) {

	float tiling [ 2 ];
	float offset [ 2 ];
	float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

	for ( int32_t k = 0; k < 2; k++ ) {

		double wide = coat.wide [ k ] > 0.0 ? coat.wide [ k ] : 1.0;
		double times = in.size [ k * 2 ] / wide;
		double start = k == 0 ? coat.offset [ k ] / wide : 1.0 - times - coat.offset [ k ] / wide;

		tiling [ k ] = static_cast < float > ( times );
		offset [ k ] = static_cast < float > ( start - stock::floor ( start ) );

	}

	for ( int32_t k = 0; k < 3; k++ )
		color [ k ] = static_cast < float > ( coat.tint [ k ] );

	coating_set ( out, "tiling", tiling, 2 );
	coating_set ( out, "offset", offset, 2 );
	coating_set ( out, "color", color, 4 );
	coating_number ( out, "metal", coat.metal );
	coating_number ( out, "rough", 1.0 - stock::clamp ( coat.smooth, 0.0, 1.0 ) );
	landing_picture ( in, coat.picture, "picture", out );
	landing_picture ( in, coat.bumps, "bumps", out );

	if ( coat.bump != 1.0 )
		coating_number ( out, "bump_scale", coat.bump );

}

void content::landing_picture ( const guest_land& in, const guest_link& link, const char* field, models::material& out ) {

	const guest_file* file = link.file == 0 ? nullptr : census_find ( in.turn.company.census, link.id );
	int32_t index = models::material_field_find ( field );

	if ( link.file != 0 && ( !file || file->asset != asset_kind::PICTURE ) )
		turning_count ( in.turn.tally.plainer, stock::text ( "pictures of terrain layers that Lathe does not read or the project does not have" ) );
	else if ( file )
		models::material_path ( out, models::material_fields [ index ] ) = stock::writer ( ).add ( in.turn.prefix ).add ( file->relative ).take ( );

	if ( file && file->asset == asset_kind::PICTURE )
		out.set |= 1ull << index;

}

void content::landing_tiles ( const guest_land& in, int32_t ( &out ) [ 2 ] ) {

	out [ 0 ] = out [ 1 ] = ( in.side - 1 + LANDING_TILE - 1 ) / LANDING_TILE;

}

void content::landing_trees ( guest_land& in, uint64_t key ) {

	int32_t details = sheets_child ( in.held, in.root, "m_DetailDatabase" );
	int32_t kinds = sheets_child ( in.held, details, "m_TreePrototypes" );
	int32_t list = sheets_child ( in.held, details, "m_TreeInstances" );
	stock::list < guest_link > links;
	uint64_t above = turning_key ( in.turn, static_cast < int64_t > ( key ), LANDING_KEY_GROUND + 1 );
	int32_t count = 0;

	for ( int32_t at = kinds < 0 ? SHEETS_NONE : in.held.nodes [ kinds ].first; at >= 0; at = in.held.nodes [ at ].next )
		links.push ( casting_link ( in.held, sheets_child ( in.held, at, "prefab" ) ) );

	for ( int32_t at = list < 0 ? SHEETS_NONE : in.held.nodes [ list ].first; at >= 0; at = in.held.nodes [ at ].next ) {

		int64_t kind = sheets_whole ( in.held, sheets_child ( in.held, at, "index" ), 0 );

		if ( kind < 0 || kind >= links.count ( ) || count >= LANDING_TREES_MOST || in.turn.depth >= TURNING_DEEPEST ) {

			turning_left ( in.turn.tally, stock::text ( count >= LANDING_TREES_MOST ? "trees past the first 2000 of a terrain" : "trees of a terrain without a model" ) );
			continue;

		}

		double wide = sheets_real ( in.held, sheets_child ( in.held, at, "widthScale" ), 1.0 );
		double half = sheets_real ( in.held, sheets_child ( in.held, at, "rotation" ), 0.0 ) * -0.5;
		const double place [ 3 ] = { landing_axis ( in.held, at, "position", "x", 0.0 ) * in.size [ 0 ], landing_axis ( in.held, at, "position", "y", 0.0 ) * in.size [ 1 ], landing_axis ( in.held, at, "position", "z", 0.0 ) * -in.size [ 2 ] };
		const double turned [ 4 ] = { 0.0, stock::sin ( half ), 0.0, stock::cos ( half ) };
		const double scale [ 3 ] = { wide, sheets_real ( in.held, sheets_child ( in.held, at, "heightScale" ), 1.0 ), wide };
		uint64_t tree = turning_key ( in.turn, static_cast < int64_t > ( key ), LANDING_KEY_TREE + count );

		if ( count == 0 )
			turning_entity ( in.turn, above, stock::text ( "Trees" ), key, LANDING_KEY_TILE );

		turning_entity ( in.turn, tree, stock::text ( "Tree" ), above, count );
		turning_numbers ( in.turn, tree, "position.value", place, 3 );
		turning_numbers ( in.turn, tree, "rotation.value", turned, 4 );
		turning_numbers ( in.turn, tree, "scale.value", scale, 3 );
		landing_tree ( in.turn, links [ static_cast < int32_t > ( kind ) ], tree );
		count++;

	}

	if ( sheets_count ( in.held, sheets_child ( in.held, details, "m_DetailPrototypes" ) ) > 0 )
		turning_left ( in.turn.tally, stock::text ( "grass and small things painted on a terrain" ) );

}

void content::landing_tree ( guest_turn& turn, const guest_link& link, uint64_t key ) {

	const int32_t* file = link.file == 0 ? nullptr : turn.company.census.known.find ( link.id );

	if ( file && turn.company.census.files [ *file ].asset == asset_kind::MODEL ) {

		const guest_model& look = casting_model_look ( turn.company, *file );
		uint64_t made = turning_model ( turn, key, stock::path_stem ( turn.company.census.files [ *file ].path ), *file, look.single ? look.root : stock::transform ( ) );

		turning_coat ( turn, made, look.coats, look.looks );

		return;

	}

	if ( !file || turn.company.census.files [ *file ].kind != guest_kind::PREFAB || !casting_of ( turn.company, *file, 0 ).ready ) {

		turning_left ( turn.tally, stock::text ( "trees of a terrain without a model" ) );
		return;

	}

	guest_turn made = { .company = turn.company, .cast = casting_of ( turn.company, *file, 0 ), .prefix = turn.prefix, .source = turn.source, .tally = turn.tally, .out = turn.out, .salt = stock::hash_of ( key ), .depth = turn.depth + 1 };
	stock::list < int32_t > roots;

	turning_gather ( made, roots );

	for ( int32_t i = 0; i < roots.count ( ); i++ )
		turning_stand ( made, roots [ i ], key, i, false );

}

void content::landing_side ( guest_land& in, const char* ending, const uint8_t* bytes, int64_t size ) {

	guest_side& made = in.turn.tally.sides.emplace ( );

	made.to = stock::writer ( ).add ( in.place ).add ( ending ).take ( );
	made.bytes.add ( bytes, static_cast < int32_t > ( size ) );

}

double content::landing_axis ( const sheet& held, int32_t node, const char* name, const char* axis, double otherwise ) {

	return sheets_real ( held, sheets_under ( held, node, name, axis ), otherwise );

}

bool content::landing_bytes ( const sheet& held, int32_t node, stock::list < uint8_t >& out ) {

	out.clear ( );

	return node >= 0 && held.nodes [ node ].kind == sheet_kind::TEXT && held.nodes [ node ].text_size > 0 && stock::hex_read ( held.letters.data ( ) + held.nodes [ node ].text, held.nodes [ node ].text_size, out );

}