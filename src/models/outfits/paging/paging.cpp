#include "models/outfits/paging/paging.h"
#include "image/bmp/bmp.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "image/resize/resize.h"
#include "image/transfer/transfer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

void models::outfits_page ( model& made, int32_t most ) {

	outfit_page page;
	int32_t pictures [ OUTFIT_PICTURES ] = { -1, -1, -1, -1, -1 };

	outfits_looks ( made, page.looks );
	outfits_shared ( made, page.looks );
	outfits_reach ( made, page.looks );

	if ( page.looks.count ( ) < 2 )
		return;

	outfits_pictures ( made, page.pictures );
	outfits_wanted ( page );
	outfits_sizes ( page, most );
	outfits_layout ( page );

	for ( int32_t layer = 0; layer < OUTFIT_PICTURES; layer++ ) {

		image::picture painted;
		model_image image;

		if ( !page.wanted [ layer ] )
			continue;

		if ( !outfits_paint ( page, static_cast < outfit_layer > ( layer ), painted ) || !image::bmp_write ( painted, image.bytes ) )
			return;

		pictures [ layer ] = made.images.count ( );
		made.images.push ( stock::move ( image ) );

	}

	outfits_move ( made, page );
	outfits_merge ( made, page, pictures );
	outfits_images ( made );

}

int32_t models::outfits_picture ( const model_part& part, outfit_layer layer ) {

	switch ( layer ) {

		case outfit_layer::BUMPS:
			return part.bumps;
		case outfit_layer::FINISH:
			return part.finish;
		case outfit_layer::GLOW:
			return part.glow_image;
		case outfit_layer::SHADE:
			return part.shade_image;
		default:
			return part.image;

	}

}

bool models::outfits_alike ( const model_part& a, const model_part& b ) {

	for ( int32_t layer = 0; layer < OUTFIT_PICTURES; layer++ )
		if ( outfits_picture ( a, static_cast < outfit_layer > ( layer ) ) != outfits_picture ( b, static_cast < outfit_layer > ( layer ) ) )
			return false;

	return stock::bytes_equal ( a.color, b.color, sizeof ( a.color ) ) && stock::bytes_equal ( a.glow, b.glow, sizeof ( a.glow ) ) && a.metal == b.metal && a.rough == b.rough && a.bump_scale == b.bump_scale && a.shade_strength == b.shade_strength;

}

void models::outfits_looks ( const model& made, stock::list < outfit_look >& out ) {

	for ( int32_t p = 0; p < made.parts.count ( ); p++ ) {

		const model_part& part = made.parts [ p ];
		int32_t found = -1;

		if ( part.color [ 3 ] < 1.0f || part.index_count == 0 )
			continue;

		for ( int32_t i = 0; i < out.count ( ) && found < 0; i++ )
			if ( outfits_alike ( out [ i ].part, part ) )
				found = i;

		if ( found < 0 ) {

			outfit_look look;

			look.part = part;
			found = out.count ( );
			out.push ( stock::move ( look ) );

		}

		out [ found ].parts.push ( p );

	}

}

void models::outfits_shared ( const model& made, stock::list < outfit_look >& looks ) {

	stock::list < int32_t > owners;
	stock::list < uint8_t > torn;

	owners.fill ( made.vertices.count ( ), -1 );
	torn.fill ( made.parts.count ( ), 1 );

	for ( int32_t l = 0; l < looks.count ( ); l++ )
		for ( int32_t part : looks [ l ].parts )
			torn [ part ] = 0;

	for ( int32_t p = 0; p < made.parts.count ( ); p++ )
		for ( int32_t i = 0; torn [ p ] && i < made.parts [ p ].index_count; i++ )
			owners [ static_cast < int32_t > ( made.indices [ made.parts [ p ].first_index + i ] ) ] = looks.count ( );

	for ( int32_t l = 0; l < looks.count ( ); l++ ) {

		for ( int32_t k = looks [ l ].parts.count ( ) - 1; k >= 0; k-- ) {

			const model_part& part = made.parts [ looks [ l ].parts [ k ] ];
			bool free = true;

			for ( int32_t i = 0; free && i < part.index_count; i++ ) {

				int32_t owner = owners [ static_cast < int32_t > ( made.indices [ part.first_index + i ] ) ];

				free = owner < 0 || owner == l;

			}

			for ( int32_t i = 0; i < part.index_count; i++ ) {

				int32_t& owner = owners [ static_cast < int32_t > ( made.indices [ part.first_index + i ] ) ];

				owner = free ? l : owner < 0 ? looks.count ( ) : owner;

			}

			if ( !free )
				looks [ l ].parts.remove ( k );

		}

	}

	for ( int32_t l = looks.count ( ) - 1; l >= 0; l-- )
		if ( looks [ l ].parts.empty ( ) )
			looks.remove ( l );

}

void models::outfits_reach ( const model& made, stock::list < outfit_look >& looks ) {

	for ( int32_t l = looks.count ( ) - 1; l >= 0; l-- ) {

		outfit_look& look = looks [ l ];
		bool first = true;
		bool pictured = false;
		int32_t span = 1;

		for ( int32_t layer = 0; layer < OUTFIT_PICTURES; layer++ )
			pictured = pictured || outfits_picture ( look.part, static_cast < outfit_layer > ( layer ) ) >= 0;

		if ( !pictured )
			continue;

		for ( int32_t p : look.parts ) {

			for ( int32_t i = 0; i < made.parts [ p ].index_count; i++ ) {

				const model_vertex& vertex = made.vertices [ static_cast < int32_t > ( made.indices [ made.parts [ p ].first_index + i ] ) ];

				for ( int32_t a = 0; a < 2; a++ ) {

					look.low [ a ] = first ? vertex.uv [ a ] : stock::min ( look.low [ a ], vertex.uv [ a ] );
					look.high [ a ] = first ? vertex.uv [ a ] : stock::max ( look.high [ a ], vertex.uv [ a ] );

				}

				first = false;

			}

		}

		bool fine = true;

		for ( int32_t a = 0; a < 2; a++ ) {

			fine = fine && stock::is_finite ( look.low [ a ] ) && stock::is_finite ( look.high [ a ] ) && look.high [ a ] - look.low [ a ] <= static_cast < float > ( OUTFIT_SPAN_MOST ) && stock::abs ( look.low [ a ] ) < 4096.0f;

			if ( !fine )
				break;

			look.off [ a ] = static_cast < int32_t > ( stock::floor ( look.low [ a ] + OUTFIT_EDGE ) );

			while ( look.high [ a ] - static_cast < float > ( look.off [ a ] ) > static_cast < float > ( span ) + OUTFIT_EDGE )
				span *= 2;

		}

		look.span = span;

		if ( !fine || span > OUTFIT_SPAN_MOST )
			looks.remove ( l );

	}

}

void models::outfits_pictures ( const model& made, stock::list < image::picture >& out ) {

	for ( int32_t i = 0; i < made.images.count ( ); i++ ) {

		const model_image& image = made.images [ i ];
		image::picture read;
		image::picture plain;
		stock::text why;
		bool shown = false;

		for ( const model_part& part : made.parts )
			shown = shown || part.image == i || part.glow_image == i;

		if ( image.bytes.empty ( ) || !image::decoding_read ( image.bytes.data ( ), image.bytes.count ( ), nullptr, read, why ) || !( shown ? image::convert_for_file ( read, image::layout::RGBA8, plain ) : image::convert ( read, image::layout::RGBA8, plain ) ) )
			plain.reset ( );

		out.push ( stock::move ( plain ) );

	}

}

void models::outfits_wanted ( outfit_page& page ) {

	const model_part& first = page.looks [ 0 ].part;

	page.wanted [ static_cast < int32_t > ( outfit_layer::COLOR ) ] = true;

	for ( const outfit_look& look : page.looks ) {

		for ( int32_t layer = 0; layer < OUTFIT_PICTURES; layer++ )
			page.wanted [ layer ] = page.wanted [ layer ] || outfits_picture ( look.part, static_cast < outfit_layer > ( layer ) ) >= 0;

		if ( look.part.metal != first.metal || look.part.rough != first.rough )
			page.wanted [ static_cast < int32_t > ( outfit_layer::FINISH ) ] = true;

		for ( float glow : look.part.glow )
			page.glow = stock::max ( page.glow, glow );

	}

	if ( page.glow > 0.0f )
		page.wanted [ static_cast < int32_t > ( outfit_layer::GLOW ) ] = true;

}

void models::outfits_sizes ( outfit_page& page, int32_t most ) {

	for ( outfit_look& look : page.looks ) {

		int32_t wanted = OUTFIT_TILE_LEAST;

		for ( int32_t layer = 0; layer < OUTFIT_PICTURES; layer++ ) {

			int32_t picture = outfits_picture ( look.part, static_cast < outfit_layer > ( layer ) );

			if ( picture >= 0 && picture < page.pictures.count ( ) )
				wanted = stock::max ( wanted, stock::max ( page.pictures [ picture ].width, page.pictures [ picture ].height ) * look.span );

		}

		look.side = OUTFIT_TILE_LEAST;

		while ( look.side < wanted && look.side < most )
			look.side *= 2;

	}

	for ( ;; ) {

		int64_t total = 0;
		int32_t widest = 0;

		for ( const outfit_look& look : page.looks ) {

			total += static_cast < int64_t > ( look.side ) * look.side;
			widest = stock::max ( widest, look.side );

		}

		if ( total <= static_cast < int64_t > ( most ) * most || widest <= OUTFIT_TILE_LEAST ) {

			page.side = widest;

			while ( static_cast < int64_t > ( page.side ) * page.side < total )
				page.side *= 2;

			return;

		}

		for ( outfit_look& look : page.looks )
			if ( look.side == widest )
				look.side /= 2;

	}

}

void models::outfits_layout ( outfit_page& page ) {

	int64_t at = 0;

	for ( int32_t side = page.side; side >= OUTFIT_TILE_LEAST; side /= 2 ) {

		for ( outfit_look& look : page.looks ) {

			if ( look.side != side )
				continue;

			int64_t cell = at / ( OUTFIT_TILE_LEAST * OUTFIT_TILE_LEAST );

			for ( int32_t bit = 0; bit < 16; bit++ ) {

				look.at [ 0 ] |= static_cast < int32_t > ( ( cell >> ( bit * 2 ) ) & 1 ) << bit;
				look.at [ 1 ] |= static_cast < int32_t > ( ( cell >> ( bit * 2 + 1 ) ) & 1 ) << bit;

			}

			look.at [ 0 ] *= OUTFIT_TILE_LEAST;
			look.at [ 1 ] *= OUTFIT_TILE_LEAST;
			at += static_cast < int64_t > ( side ) * side;

		}

	}

}

int32_t models::outfits_border ( int32_t side ) {

	return stock::max ( side / 64, 1 );

}

int32_t models::outfits_cell ( const outfit_look& look ) {

	return stock::max ( ( look.side - outfits_border ( look.side ) * 2 ) / look.span, 1 );

}

void models::outfits_plain ( const outfit_page& page, const outfit_look& look, outfit_layer layer, const uint8_t* read, uint8_t* out ) {

	const model_part& part = look.part;

	switch ( layer ) {

		case outfit_layer::BUMPS: {

			float x = ( static_cast < float > ( read ? read [ 0 ] : 128 ) / 255.0f * 2.0f - 1.0f ) * ( read ? part.bump_scale : 0.0f );
			float y = ( static_cast < float > ( read ? read [ 1 ] : 128 ) / 255.0f * 2.0f - 1.0f ) * ( read ? part.bump_scale : 0.0f );
			float z = read ? static_cast < float > ( read [ 2 ] ) / 255.0f * 2.0f - 1.0f : 1.0f;
			float length = stock::sqrt ( x * x + y * y + z * z );
			float scale = length > 0.0f ? 1.0f / length : 0.0f;

			out [ 0 ] = image::unit_to_8 ( x * scale * 0.5f + 0.5f );
			out [ 1 ] = image::unit_to_8 ( y * scale * 0.5f + 0.5f );
			out [ 2 ] = image::unit_to_8 ( z * scale * 0.5f + 0.5f );
			out [ 3 ] = 255;

			break;

		}

		case outfit_layer::FINISH:
			out [ 0 ] = 255;
			out [ 1 ] = image::unit_to_8 ( part.rough * static_cast < float > ( read ? read [ 1 ] : 255 ) / 255.0f );
			out [ 2 ] = image::unit_to_8 ( part.metal * static_cast < float > ( read ? read [ 2 ] : 255 ) / 255.0f );
			out [ 3 ] = 255;

			break;

		case outfit_layer::GLOW:
			for ( int32_t a = 0; a < 3; a++ )
				out [ a ] = image::srgb8_from_linear ( ( page.glow > 0.0f ? part.glow [ a ] / page.glow : 0.0f ) * image::transfer_now.linear [ read ? read [ a ] : 255 ] );

			out [ 3 ] = 255;

			break;

		case outfit_layer::SHADE:
			out [ 0 ] = image::unit_to_8 ( 1.0f + ( static_cast < float > ( read ? read [ 0 ] : 255 ) / 255.0f - 1.0f ) * part.shade_strength );
			out [ 1 ] = 255;
			out [ 2 ] = 255;
			out [ 3 ] = 255;

			break;

		default:
			for ( int32_t a = 0; a < 3; a++ )
				out [ a ] = image::srgb8_from_linear ( part.color [ a ] * image::transfer_now.linear [ read ? read [ a ] : 255 ] );

			out [ 3 ] = read ? read [ 3 ] : 255;

			break;

	}

}

bool models::outfits_paint ( const outfit_page& page, outfit_layer layer, image::picture& out ) {

	if ( !out.create ( page.side, page.side, image::layout::RGBA8 ) )
		return false;

	stock::bytes_fill ( out.pixels, 0, out.bytes ( ) );
	out.srgb = layer == outfit_layer::COLOR || layer == outfit_layer::GLOW;

	for ( const outfit_look& look : page.looks )
		if ( !outfits_paint_look ( page, look, layer, out ) )
			return false;

	return true;

}

bool models::outfits_paint_look ( const outfit_page& page, const outfit_look& look, outfit_layer layer, image::picture& out ) {

	int32_t picture = outfits_picture ( look.part, layer );
	int32_t border = outfits_border ( look.side );
	int32_t cell = outfits_cell ( look );
	bool read = picture >= 0 && picture < page.pictures.count ( ) && !page.pictures [ picture ].empty ( );
	image::picture fitted;

	if ( read ) {

		const image::picture& from = page.pictures [ picture ];

		if ( from.width == cell && from.height == cell )
			fitted = from;
		else if ( !image::resize ( from, cell, cell, from.width > cell || from.height > cell ? image::filter::BOX : image::filter::BILINEAR, fitted ) )
			return false;

	}

	for ( int32_t y = 0; y < look.side; y++ ) {

		uint8_t* to = out.row ( look.at [ 1 ] + y ) + static_cast < int64_t > ( look.at [ 0 ] ) * 4;
		const uint8_t* from = read ? fitted.row ( ( y - border + cell ) % cell ) : nullptr;

		for ( int32_t x = 0; x < look.side; x++ )
			outfits_plain ( page, look, layer, from ? from + static_cast < int64_t > ( ( x - border + cell ) % cell ) * 4 : nullptr, to + static_cast < int64_t > ( x ) * 4 );

	}

	return true;

}

void models::outfits_move ( model& made, const outfit_page& page ) {

	stock::list < uint8_t > done;
	float scale = 1.0f / static_cast < float > ( page.side );

	done.fill ( made.vertices.count ( ), 0 );

	for ( const outfit_look& look : page.looks ) {

		float cell = static_cast < float > ( outfits_cell ( look ) );
		float border = static_cast < float > ( outfits_border ( look.side ) );
		bool plain = look.high [ 0 ] == 1.0f && look.low [ 0 ] == 0.0f && look.span == 1;

		for ( int32_t p : look.parts ) {

			for ( int32_t i = 0; i < made.parts [ p ].index_count; i++ ) {

				int32_t v = static_cast < int32_t > ( made.indices [ made.parts [ p ].first_index + i ] );

				if ( done [ v ] )
					continue;

				done [ v ] = 1;

				for ( int32_t a = 0; a < 2; a++ ) {

					float within = made.vertices [ v ].uv [ a ] - static_cast < float > ( look.off [ a ] );

					if ( plain )
						within = stock::is_finite ( within ) ? stock::clamp ( within, 0.0f, 1.0f ) : 0.5f;

					made.vertices [ v ].uv [ a ] = ( static_cast < float > ( look.at [ a ] ) + border + within * cell ) * scale;

				}

			}

		}

	}

}

void models::outfits_merge ( model& made, const outfit_page& page, const int32_t* pictures ) {

	stock::list < uint32_t > indices;
	stock::list < model_part > parts;
	stock::list < uint8_t > paged;
	bool finished = page.wanted [ static_cast < int32_t > ( outfit_layer::FINISH ) ];

	paged.fill ( made.parts.count ( ), 0 );

	for ( const outfit_look& look : page.looks )
		for ( int32_t p : look.parts )
			paged [ p ] = 1;

	for ( int32_t p = 0; p < made.parts.count ( ); p++ ) {

		model_part merged = made.parts [ p ];

		if ( paged [ p ] == 2 )
			continue;

		merged.first_index = indices.count ( );
		indices.add ( made.indices.data ( ) + made.parts [ p ].first_index, made.parts [ p ].index_count );

		if ( paged [ p ] ) {

			for ( int32_t o = p + 1; o < made.parts.count ( ); o++ ) {

				const model_part& other = made.parts [ o ];

				if ( paged [ o ] != 1 || other.skin != merged.skin || ( merged.skin < 0 && other.node != merged.node ) || other.cutout != merged.cutout )
					continue;

				indices.add ( made.indices.data ( ) + other.first_index, other.index_count );
				paged [ o ] = 2;

			}

			for ( int32_t a = 0; a < 3; a++ ) {

				merged.color [ a ] = 1.0f;
				merged.glow [ a ] = page.glow;

			}

			merged.metal = finished ? 1.0f : merged.metal;
			merged.rough = finished ? 1.0f : merged.rough;
			merged.bump_scale = 1.0f;
			merged.shade_strength = 1.0f;
			merged.image = pictures [ static_cast < int32_t > ( outfit_layer::COLOR ) ];
			merged.bumps = pictures [ static_cast < int32_t > ( outfit_layer::BUMPS ) ];
			merged.finish = pictures [ static_cast < int32_t > ( outfit_layer::FINISH ) ];
			merged.glow_image = pictures [ static_cast < int32_t > ( outfit_layer::GLOW ) ];
			merged.shade_image = pictures [ static_cast < int32_t > ( outfit_layer::SHADE ) ];

		}

		merged.index_count = indices.count ( ) - merged.first_index;
		parts.push ( stock::move ( merged ) );

	}

	made.indices = stock::move ( indices );
	made.parts = stock::move ( parts );

}

void models::outfits_images ( model& made ) {

	stock::list < int32_t > places;
	stock::list < model_image > kept;

	places.fill ( made.images.count ( ), -1 );

	for ( model_part& part : made.parts ) {

		int32_t* pictures [ OUTFIT_PICTURES ] = { &part.image, &part.bumps, &part.finish, &part.glow_image, &part.shade_image };

		for ( int32_t* picture : pictures ) {

			if ( *picture < 0 || *picture >= places.count ( ) )
				continue;

			if ( places [ *picture ] < 0 ) {

				places [ *picture ] = kept.count ( );
				kept.push ( stock::move ( made.images [ *picture ] ) );

			}

			*picture = places [ *picture ];

		}

	}

	made.images = stock::move ( kept );

}