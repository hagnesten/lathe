#include "sound/formats/vorbis/encoding/encoding.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

const sound::encoding_spread encoding_spreads [ ENCODING_SPREADS ] = { { 4, 1, 1 }, { 4, 1, 1 }, { 4, 2, 1 }, { 2, 4, 1 }, { 2, 7, 1 }, { 2, 15, 1 }, { 1, 64, ENCODING_COARSE }, { 1, 64, ENCODING_COARSEST } };

const int8_t encoding_passes [ ENCODING_CLASSES ] [ 3 ] = { { -1, -1, -1 }, { 0, -1, -1 }, { 1, -1, -1 }, { 2, -1, -1 }, { 3, -1, -1 }, { 4, -1, -1 }, { 5, -1, -1 }, { 6, 5, -1 }, { 7, 6, 5 } };

int32_t sound::encoding_cut ( int32_t quality ) {

	const int32_t cuts [ ENCODING_QUALITY_MOST ] = { 10000, 12000, 14000, 15500, 17000, 18000, 19000, 20000, 22000, 24000 };

	return cuts [ quality - 1 ];

}

void sound::encoding_floor ( vorbis_encoder& at, int32_t kind ) {

	vorbis_floor made;
	stock::list < int32_t > places;
	stock::list < encoding_span > spans;
	int32_t posts = kind ? ENCODING_POSTS_LONG : ENCODING_POSTS_SHORT;
	int32_t half = at.setup.blocks [ kind ] / 2;
	double bin = at.setup.sample_rate * 0.5 / half;
	double top = floors_bark ( half * bin );
	int32_t place = 0;

	for ( int32_t i = 0; i < posts; i++ ) {

		int32_t before = place;

		while ( place < half && floors_bark ( place * bin ) * ( posts + 1 ) < top * ( i + 1 ) )
			place++;

		place = stock::min ( stock::max ( place, before + 1 ), half - posts + i );
		places.push ( place );

	}

	made.multiplier = 2;
	made.xs.push ( 0 );
	made.xs.push ( half );
	spans.push ( { 0, posts } );

	for ( int32_t s = 0; s < spans.count ( ); s++ ) {

		encoding_span one = spans [ s ];
		int32_t middle = ( one.low + one.high ) / 2;

		if ( one.low >= one.high )
			continue;

		made.xs.push ( places [ middle ] );
		spans.push ( { one.low, middle } );
		spans.push ( { middle + 1, one.high } );

	}

	for ( int32_t p = 0; p < posts / ENCODING_POSTS_EACH; p++ ) {

		made.partition_classes.push ( p );
		made.class_dimensions [ p ] = ENCODING_POSTS_EACH;
		made.subclass_books [ p ] [ 0 ] = ENCODING_FLOOR_BOOK + ( kind ? 0 : ENCODING_POSTS_LONG / ENCODING_POSTS_EACH ) + p;

	}

	setup_floor_order ( made );
	at.setup.floors.push ( stock::move ( made ) );

}

void sound::encoding_books ( vorbis_encoder& at ) {

	at.setup.books.resize ( ENCODING_BOOKS );
	at.counts.resize ( ENCODING_BOOKS );

	for ( int32_t b = 0; b < ENCODING_BOOKS; b++ ) {

		int32_t dimensions = b == ENCODING_CLASS_BOOK ? 2 : 1;
		int32_t entries = b == ENCODING_CLASS_BOOK ? ENCODING_CLASSES * ENCODING_CLASSES : ENCODING_FLOOR_ENTRIES;

		if ( b >= ENCODING_SPREAD_BOOK && b < ENCODING_SPREAD_BOOK + ENCODING_SPREADS ) {

			const encoding_spread& spread = encoding_spreads [ b - ENCODING_SPREAD_BOOK ];

			dimensions = spread.dimensions;
			entries = 1;

			for ( int32_t d = 0; d < dimensions; d++ )
				entries *= spread.most * 2 + 1;

		}

		at.setup.books [ b ].dimensions = dimensions;
		at.counts [ b ].resize ( entries );

	}

}

bool sound::encoding_start ( vorbis_encoder& at, const clip& from, int32_t quality ) {

	vorbis_mapping mapping;

	if ( from.frames <= 0 || from.channels <= 0 || from.channels > SETUP_CHANNELS_MOST )
		return false;

	at.from = &from;
	at.quality = stock::clamp ( quality, 1, ENCODING_QUALITY_MOST );
	at.setup.channels = from.channels;
	at.setup.sample_rate = from.sample_rate;
	at.setup.blocks [ 0 ] = ENCODING_SHORT;
	at.setup.blocks [ 1 ] = ENCODING_LONG;
	encoding_books ( at );

	for ( int32_t kind = 0; kind < 2; kind++ ) {

		int32_t half = at.setup.blocks [ kind ] / 2;
		int64_t cut = static_cast < int64_t > ( encoding_cut ( at.quality ) ) * 2 * half / from.sample_rate + 1;
		vorbis_residue residue;
		vorbis_mode mode;

		transform_prepare ( at.transforms [ kind ], half * 2 );
		transform_slope ( half, at.slopes [ kind ] );
		masking_prepare ( at.maskings [ kind ], half, from.sample_rate );
		encoding_floor ( at, kind );
		residue.type = 2;
		residue.partition_size = ENCODING_PARTITION;
		residue.classifications = ENCODING_CLASSES;
		residue.classbook = ENCODING_CLASS_BOOK;
		residue.end = static_cast < int32_t > ( stock::min < int64_t > ( cut, half ) * from.channels + ENCODING_PARTITION - 1 ) / ENCODING_PARTITION * ENCODING_PARTITION;
		residue.end = stock::min ( residue.end, half * from.channels / ENCODING_PARTITION * ENCODING_PARTITION );
		at.setup.residues.push ( stock::move ( residue ) );
		mode.long_block = kind != 0;
		mode.mapping = kind;
		at.setup.modes.push ( mode );
		mapping = vorbis_mapping ( );
		mapping.floors [ 0 ] = kind;
		mapping.residues [ 0 ] = kind;
		setup_pairs ( from.channels, mapping );
		at.setup.mappings.push ( stock::move ( mapping ) );

	}

	at.whole.resize ( from.channels );
	at.block.resize ( ENCODING_LONG );
	at.spectrum.resize ( ENCODING_LONG / 2 );
	at.curve.resize ( ENCODING_LONG / 2 );
	encoding_blocks ( at );

	return true;

}

void sound::encoding_attacks ( const clip& from, stock::list < bool >& out ) {

	int32_t cells = ( from.frames + ENCODING_CELL - 1 ) / ENCODING_CELL;
	stock::list < double > loud;

	loud.resize ( cells );
	out.resize ( cells );

	for ( int32_t c = 0; c < from.channels; c++ ) {

		const float* samples = from.plane ( c );
		float before = 0.0f;
		float last = 0.0f;

		for ( int32_t i = 0; i < from.frames; i++ ) {

			float sharp = samples [ i ] - 2.0f * last + before;

			before = last;
			last = samples [ i ];
			loud [ i / ENCODING_CELL ] += static_cast < double > ( sharp * sharp );

		}

	}

	for ( int32_t i = 0; i < cells; i++ ) {

		double sum = 0.0;
		int32_t count = stock::min ( i, ENCODING_CELLS_BEFORE );

		for ( int32_t j = i - count; j < i; j++ )
			sum += loud [ j ];

		out [ i ] = loud [ i ] > ENCODING_ATTACK_LEAST * ENCODING_CELL && loud [ i ] * stock::max ( count, 1 ) > sum * ENCODING_ATTACK;

	}

}

void sound::encoding_blocks ( vorbis_encoder& at ) {

	stock::list < bool > attacks;
	encoding_block now;

	encoding_attacks ( *at.from, attacks );
	at.blocks.push ( now );

	while ( now.middle < at.from->frames ) {

		int64_t behind = at.setup.blocks [ now.long_block ? 1 : 0 ] / 4;
		int64_t next = now.middle + behind + ENCODING_LONG / 4;
		bool calm = true;

		for ( int64_t cell = stock::max < int64_t > ( next - ENCODING_LONG / 2, 0 ) / ENCODING_CELL; calm && cell < attacks.count ( ) && cell * ENCODING_CELL < next + ENCODING_LONG / 2; cell++ )
			calm = !attacks [ static_cast < int32_t > ( cell ) ];

		now.long_block = calm;
		now.middle = calm ? next : now.middle + behind + ENCODING_SHORT / 4;
		at.blocks.push ( now );

	}

}

void sound::encoding_raw ( vorbis_encoder& at, uint32_t value, int32_t count ) {

	at.symbols.push ( ENCODING_RAW << 24 | static_cast < uint32_t > ( count ) << 16 | value );

}

void sound::encoding_symbol ( vorbis_encoder& at, int32_t book, int32_t entry ) {

	at.symbols.push ( static_cast < uint32_t > ( book ) << 24 | static_cast < uint32_t > ( entry ) );
	at.counts [ book ] [ entry ]++;

}

void sound::encoding_fit ( const vorbis_encoder& at, int32_t kind, vorbis_floor_data& data ) {

	const vorbis_floor& floor = at.setup.floors [ kind ];
	double steps [ MASKING_BANDS_MOST ] = { };
	int32_t finals [ SETUP_FLOOR1_VALUES_MOST ] = { };

	masking_steps ( at.maskings [ kind ], at.spectrum.data ( ), at.quality, steps );

	for ( int32_t i = 0; i < floor.xs.count ( ); i++ ) {

		double wanted = masking_at ( at.maskings [ kind ], steps, floor.xs [ i ] ) / FLOORS_DB_STEP + 255.0;
		int32_t y = stock::clamp ( stock::round_to_int32 ( wanted / floor.multiplier ), 0, ENCODING_FLOOR_ENTRIES - 1 );

		if ( i < 2 ) {

			finals [ i ] = y;
			data.ys [ i ] = y;

			continue;

		}

		int32_t low = floor.low_neighbors [ i ];
		int32_t high = floor.high_neighbors [ i ];
		int32_t guess = floors_point ( floor.xs [ low ], finals [ low ], floor.xs [ high ], finals [ high ], floor.xs [ i ] );
		int32_t room = stock::min ( ENCODING_FLOOR_ENTRIES - guess, guess );
		int32_t off = y - guess;

		if ( stock::abs ( off ) <= 1 )
			off = 0;

		finals [ i ] = guess + off;

		if ( off < 0 )
			data.ys [ i ] = off < -room ? room - off - 1 : -off * 2 - 1;
		else
			data.ys [ i ] = off >= room ? off + room : off * 2;

	}

	data.used = true;

}

bool sound::encoding_channel ( vorbis_encoder& at, int32_t index, int32_t channel, vorbis_floor_data& data ) {

	const encoding_block& now = at.blocks [ index ];
	int32_t kind = now.long_block ? 1 : 0;
	int32_t size = at.setup.blocks [ kind ];
	int32_t half = size / 2;
	int32_t left = index > 0 && at.blocks [ index - 1 ].long_block && now.long_block ? 1 : 0;
	int32_t right = index + 1 < at.blocks.count ( ) && at.blocks [ index + 1 ].long_block && now.long_block ? 1 : 0;
	const float* samples = at.from->plane ( setup_channel ( at.setup.channels, channel ) );
	const float* spectrum = at.spectrum.data ( );
	stock::list < int32_t >& whole = at.whole [ channel ];
	int64_t start = now.middle - half;
	bool sounds = false;

	data.used = false;
	whole.clear ( );
	whole.resize ( half );

	for ( int32_t i = 0; i < size; i++ ) {

		int64_t frame = start + i;

		at.block [ i ] = frame >= 0 && frame < at.from->frames ? samples [ frame ] : 0.0f;
		sounds = sounds || at.block [ i ] != 0.0f;

	}

	if ( !sounds )
		return false;

	transform_window ( at.block.data ( ), size, at.slopes [ left ].data ( ), at.setup.blocks [ left ] / 2, at.slopes [ right ].data ( ), at.setup.blocks [ right ] / 2 );
	transform_forward ( at.transforms [ kind ], at.block.data ( ), at.spectrum.data ( ) );
	encoding_fit ( at, kind, data );
	floors_curve ( at.setup.floors [ kind ], data, half, at.curve.data ( ) );
	data.used = false;

	for ( int32_t i = 0; i < stock::min ( half, at.setup.residues [ kind ].end / at.setup.channels ); i++ ) {

		float value = stock::clamp ( spectrum [ i ] / at.curve [ i ], static_cast < float > ( -ENCODING_LARGEST ), static_cast < float > ( ENCODING_LARGEST ) );

		whole [ i ] = static_cast < int32_t > ( value < 0.0f ? value - ENCODING_ROUND : value + ENCODING_ROUND );
		data.used = data.used || whole [ i ] != 0;

	}

	return data.used;

}

void sound::encoding_floor_symbols ( vorbis_encoder& at, int32_t kind, const vorbis_floor_data& data ) {

	const vorbis_floor& floor = at.setup.floors [ kind ];

	encoding_raw ( at, data.used ? 1 : 0, 1 );

	if ( !data.used )
		return;

	encoding_raw ( at, static_cast < uint32_t > ( data.ys [ 0 ] ), 7 );
	encoding_raw ( at, static_cast < uint32_t > ( data.ys [ 1 ] ), 7 );

	for ( int32_t i = 2; i < floor.xs.count ( ); i++ )
		encoding_symbol ( at, floor.subclass_books [ ( i - 2 ) / ENCODING_POSTS_EACH ] [ 0 ], data.ys [ i ] );

}

void sound::encoding_couple ( stock::list < int32_t >& first, stock::list < int32_t >& second, int32_t half ) {

	for ( int32_t i = 0; i < half; i++ ) {

		int32_t a = first [ i ];
		int32_t b = second [ i ];
		int32_t larger = stock::abs ( a ) > stock::abs ( b ) ? a : b;

		first [ i ] = larger;
		second [ i ] = larger > 0 ? a - b : b - a;

	}

}

int32_t sound::encoding_class ( const int32_t* values ) {

	int32_t most = 0;
	int32_t sounding = 0;

	for ( int32_t i = 0; i < ENCODING_PARTITION; i++ ) {

		most = stock::max ( most, stock::abs ( values [ i ] ) );
		sounding += values [ i ] != 0 ? 1 : 0;

	}

	if ( most <= 1 )
		return most == 0 ? 0 : sounding <= ENCODING_SPARSE ? 1 : 2;

	if ( most <= 15 )
		return most <= 2 ? 3 : most <= 4 ? 4 : most <= 7 ? 5 : 6;

	return most <= 64 * ENCODING_COARSE ? 7 : 8;

}

void sound::encoding_values ( vorbis_encoder& at, int32_t spread, int32_t* values ) {

	const encoding_spread& each = encoding_spreads [ spread ];

	for ( int32_t i = 0; i < ENCODING_PARTITION; i += each.dimensions ) {

		int32_t entry = 0;
		int32_t scale = 1;

		for ( int32_t d = 0; d < each.dimensions; d++ ) {

			int32_t value = values [ i + d ];
			int32_t steps = stock::clamp ( ( stock::abs ( value ) + each.step / 2 ) / each.step, 0, each.most ) * ( value < 0 ? -1 : 1 );

			values [ i + d ] -= steps * each.step;
			entry += ( steps + each.most ) * scale;
			scale *= each.most * 2 + 1;

		}

		encoding_symbol ( at, ENCODING_SPREAD_BOOK + spread, entry );

	}

}

void sound::encoding_residue ( vorbis_encoder& at, int32_t kind ) {

	int32_t channels = at.setup.channels;
	int32_t partitions = at.setup.residues [ kind ].end / ENCODING_PARTITION;

	at.woven.resize ( partitions * ENCODING_PARTITION );
	at.classes.resize ( partitions + 1 );
	at.classes [ partitions ] = 0;

	for ( int32_t i = 0; i < at.woven.count ( ); i++ )
		at.woven [ i ] = at.whole [ i % channels ] [ i / channels ];

	for ( int32_t p = 0; p < partitions; p++ )
		at.classes [ p ] = encoding_class ( at.woven.data ( ) + p * ENCODING_PARTITION );

	for ( int32_t pass = 0; pass < 3; pass++ ) {

		for ( int32_t p = 0; p < partitions; p++ ) {

			if ( pass == 0 && p % 2 == 0 )
				encoding_symbol ( at, ENCODING_CLASS_BOOK, at.classes [ p ] * ENCODING_CLASSES + at.classes [ p + 1 ] );

			int32_t spread = encoding_passes [ at.classes [ p ] ] [ pass ];

			if ( spread >= 0 )
				encoding_values ( at, spread, at.woven.data ( ) + p * ENCODING_PARTITION );

		}

	}

}

void sound::encoding_packet ( vorbis_encoder& at, int32_t index ) {

	const encoding_block& now = at.blocks [ index ];
	const vorbis_mapping& mapping = at.setup.mappings [ now.long_block ? 1 : 0 ];
	int32_t kind = now.long_block ? 1 : 0;
	bool any = false;

	at.packets.push ( at.symbols.count ( ) );
	encoding_raw ( at, 0, 1 );
	encoding_raw ( at, static_cast < uint32_t > ( kind ), 1 );

	if ( now.long_block ) {

		encoding_raw ( at, index > 0 && at.blocks [ index - 1 ].long_block ? 1 : 0, 1 );
		encoding_raw ( at, index + 1 < at.blocks.count ( ) && at.blocks [ index + 1 ].long_block ? 1 : 0, 1 );

	}

	for ( int32_t c = 0; c < at.setup.channels; c++ ) {

		vorbis_floor_data data;

		any = encoding_channel ( at, index, c, data ) || any;
		encoding_floor_symbols ( at, kind, data );

	}

	if ( !any )
		return;

	for ( int32_t i = 0; i < mapping.magnitudes.count ( ); i++ )
		encoding_couple ( at.whole [ mapping.magnitudes [ i ] ], at.whole [ mapping.angles [ i ] ], at.setup.blocks [ kind ] / 2 );

	encoding_residue ( at, kind );

}

void sound::encoding_comment ( vorbis_sink& to, const char* name, int32_t value ) {

	stock::text words = stock::writer ( ).add ( name ).number ( value ).take ( );

	sink_put ( to, static_cast < uint32_t > ( words.size ( ) ), 32 );
	sink_word ( to, words.get ( ), words.size ( ) );

}

void sound::encoding_heads ( const vorbis_encoder& at, vorbis_sink ( &heads ) [ 3 ] ) {

	const char* maker = "Lathe";
	vorbis_sink& setup = heads [ 2 ];

	for ( int32_t h = 0; h < 3; h++ ) {

		sink_put ( heads [ h ], static_cast < uint32_t > ( h * 2 + 1 ), 8 );
		sink_word ( heads [ h ], "vorbis", 6 );

	}

	sink_put ( heads [ 0 ], 0, 32 );
	sink_put ( heads [ 0 ], static_cast < uint32_t > ( at.setup.channels ), 8 );
	sink_put ( heads [ 0 ], static_cast < uint32_t > ( at.setup.sample_rate ), 32 );
	sink_put ( heads [ 0 ], 0, 32 );
	sink_put ( heads [ 0 ], 0, 32 );
	sink_put ( heads [ 0 ], 0, 32 );
	sink_put ( heads [ 0 ], static_cast < uint32_t > ( vorbis_ilog ( ENCODING_SHORT ) - 1 ), 4 );
	sink_put ( heads [ 0 ], static_cast < uint32_t > ( vorbis_ilog ( ENCODING_LONG ) - 1 ), 4 );
	sink_put ( heads [ 0 ], 1, 1 );
	sink_put ( heads [ 1 ], 5, 32 );
	sink_word ( heads [ 1 ], maker, 5 );
	sink_put ( heads [ 1 ], at.from->has_loop ( ) ? 2 : 0, 32 );

	if ( at.from->has_loop ( ) ) {

		encoding_comment ( heads [ 1 ], "LOOPSTART=", at.from->loop_start );
		encoding_comment ( heads [ 1 ], "LOOPLENGTH=", at.from->loop_end - at.from->loop_start );

	}

	sink_put ( heads [ 1 ], 1, 1 );
	sink_put ( setup, ENCODING_BOOKS - 1, 8 );

	for ( int32_t b = 0; b < ENCODING_BOOKS; b++ ) {

		bool spread = b >= ENCODING_SPREAD_BOOK && b < ENCODING_SPREAD_BOOK + ENCODING_SPREADS;
		const encoding_spread& each = encoding_spreads [ spread ? b - ENCODING_SPREAD_BOOK : 0 ];

		sink_book ( setup, at.setup.books [ b ], spread ? each.most : 0, each.step );

	}

	sink_put ( setup, 0, 6 );
	sink_put ( setup, 0, 16 );
	sink_put ( setup, 1, 6 );

	for ( const vorbis_floor& floor : at.setup.floors ) {

		int32_t range = vorbis_ilog ( static_cast < uint32_t > ( floor.xs [ 1 ] ) ) - 1;

		sink_put ( setup, 1, 16 );
		sink_put ( setup, static_cast < uint32_t > ( floor.partition_classes.count ( ) ), 5 );

		for ( int32_t one : floor.partition_classes )
			sink_put ( setup, static_cast < uint32_t > ( one ), 4 );

		for ( int32_t one : floor.partition_classes ) {

			sink_put ( setup, ENCODING_POSTS_EACH - 1, 3 );
			sink_put ( setup, 0, 2 );
			sink_put ( setup, static_cast < uint32_t > ( floor.subclass_books [ one ] [ 0 ] + 1 ), 8 );

		}

		sink_put ( setup, static_cast < uint32_t > ( floor.multiplier - 1 ), 2 );
		sink_put ( setup, static_cast < uint32_t > ( range ), 4 );

		for ( int32_t i = 2; i < floor.xs.count ( ); i++ )
			sink_put ( setup, static_cast < uint32_t > ( floor.xs [ i ] ), range );

	}

	sink_put ( setup, 1, 6 );

	for ( const vorbis_residue& residue : at.setup.residues ) {

		sink_put ( setup, 2, 16 );
		sink_put ( setup, 0, 24 );
		sink_put ( setup, static_cast < uint32_t > ( residue.end ), 24 );
		sink_put ( setup, ENCODING_PARTITION - 1, 24 );
		sink_put ( setup, ENCODING_CLASSES - 1, 6 );
		sink_put ( setup, ENCODING_CLASS_BOOK, 8 );

		for ( const auto& passes : encoding_passes ) {

			sink_put ( setup, ( passes [ 0 ] >= 0 ? 1u : 0u ) | ( passes [ 1 ] >= 0 ? 2u : 0u ) | ( passes [ 2 ] >= 0 ? 4u : 0u ), 3 );
			sink_put ( setup, 0, 1 );

		}

		for ( const auto& passes : encoding_passes )
			for ( int8_t pass : passes )
				if ( pass >= 0 )
					sink_put ( setup, static_cast < uint32_t > ( ENCODING_SPREAD_BOOK + pass ), 8 );

	}

	sink_put ( setup, 1, 6 );

	for ( const vorbis_mapping& mapping : at.setup.mappings ) {

		int32_t bits = vorbis_ilog ( static_cast < uint32_t > ( at.setup.channels - 1 ) );

		sink_put ( setup, 0, 16 );
		sink_put ( setup, 0, 1 );
		sink_put ( setup, mapping.magnitudes.empty ( ) ? 0 : 1, 1 );

		if ( !mapping.magnitudes.empty ( ) )
			sink_put ( setup, static_cast < uint32_t > ( mapping.magnitudes.count ( ) - 1 ), 8 );

		for ( int32_t i = 0; i < mapping.magnitudes.count ( ); i++ ) {

			sink_put ( setup, static_cast < uint32_t > ( mapping.magnitudes [ i ] ), bits );
			sink_put ( setup, static_cast < uint32_t > ( mapping.angles [ i ] ), bits );

		}

		sink_put ( setup, 0, 2 );
		sink_put ( setup, 0, 8 );
		sink_put ( setup, static_cast < uint32_t > ( mapping.floors [ 0 ] ), 8 );
		sink_put ( setup, static_cast < uint32_t > ( mapping.residues [ 0 ] ), 8 );

	}

	sink_put ( setup, 1, 6 );

	for ( const vorbis_mode& mode : at.setup.modes ) {

		sink_put ( setup, mode.long_block ? 1 : 0, 1 );
		sink_put ( setup, 0, 32 );
		sink_put ( setup, static_cast < uint32_t > ( mode.mapping ), 8 );

	}

	sink_put ( setup, 1, 1 );

}

void sound::encoding_write ( const vorbis_encoder& at, stock::list < uint8_t >& out ) {

	vorbis_sink heads [ 3 ];
	ogg_writer pages;

	encoding_heads ( at, heads );
	pages.serial = static_cast < uint32_t > ( at.from->frames ) * 2654435761u ^ static_cast < uint32_t > ( at.symbols.count ( ) );
	ogg_put ( pages, heads [ 0 ].bytes, 0, true, false, out );
	ogg_put ( pages, heads [ 1 ].bytes, 0, false, false, out );
	ogg_put ( pages, heads [ 2 ].bytes, 0, true, false, out );

	for ( int32_t p = 0; p < at.packets.count ( ); p++ ) {

		vorbis_sink packet;
		int32_t end = p + 1 < at.packets.count ( ) ? at.packets [ p + 1 ] : at.symbols.count ( );

		for ( int32_t i = at.packets [ p ]; i < end; i++ ) {

			uint32_t symbol = at.symbols [ i ];

			if ( symbol >> 24 == ENCODING_RAW )
				sink_put ( packet, symbol & 0xffffu, static_cast < int32_t > ( symbol >> 16 & 0xffu ) );
			else
				sink_symbol ( packet, at.setup.books [ static_cast < int32_t > ( symbol >> 24 ) ], static_cast < int32_t > ( symbol & 0xffffffu ) );

		}

		ogg_put ( pages, packet.bytes, stock::min < int64_t > ( at.blocks [ p ].middle, at.from->frames ), false, p + 1 == at.packets.count ( ), out );

	}

}

bool sound::encoding_ogg ( const clip& from, int32_t quality, stock::list < uint8_t >& out ) {

	vorbis_encoder at;

	out.clear ( );

	if ( !encoding_start ( at, from, quality ) )
		return false;

	for ( int32_t i = 0; i < at.blocks.count ( ); i++ )
		encoding_packet ( at, i );

	for ( int32_t b = 0; b < ENCODING_BOOKS; b++ )
		sink_shape ( at.setup.books [ b ], at.counts [ b ] );

	encoding_write ( at, out );

	return true;

}