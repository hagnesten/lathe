#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "sound/formats/ogg/ogg.h"
#include "sound/formats/vorbis/floors/floors.h"
#include "sound/formats/vorbis/masking/masking.h"
#include "sound/formats/vorbis/setup/setup.h"
#include "sound/formats/vorbis/sink/sink.h"
#include "sound/formats/vorbis/transform/transform.h"
#include "sound/sources/clip/clip.h"

#define ENCODING_SHORT 256
#define ENCODING_LONG 2048
#define ENCODING_CELL 128
#define ENCODING_CELLS_BEFORE 6
#define ENCODING_ATTACK 10.0
#define ENCODING_ATTACK_LEAST 1.0e-6
#define ENCODING_PARTITION 32
#define ENCODING_CLASSES 9
#define ENCODING_CLASS_BOOK 0
#define ENCODING_SPREAD_BOOK 1
#define ENCODING_SPREADS 8
#define ENCODING_FLOOR_BOOK 9
#define ENCODING_POSTS_EACH 4
#define ENCODING_POSTS_LONG 28
#define ENCODING_POSTS_SHORT 12
#define ENCODING_BOOKS 19
#define ENCODING_FLOOR_ENTRIES 128
#define ENCODING_COARSE 31
#define ENCODING_COARSEST 3999
#define ENCODING_LARGEST 255000
#define ENCODING_SPARSE 5
#define ENCODING_ROUND 0.44f
#define ENCODING_RAW 255u
#define ENCODING_QUALITY_MOST 10

namespace sound {

	struct encoding_spread {

		int32_t dimensions;
		int32_t most;
		int32_t step;

	};

	struct encoding_span {

		int32_t low;
		int32_t high;

	};

	struct encoding_block {

		int64_t middle = 0;
		bool long_block = true;

	};

	struct vorbis_encoder {

		const clip* from = nullptr;
		int32_t quality = MASKING_MIDDLE;
		vorbis_setup setup;
		vorbis_transform transforms [ 2 ];
		vorbis_masking maskings [ 2 ];
		stock::list < float > slopes [ 2 ];
		stock::list < encoding_block > blocks;
		stock::list < uint32_t > symbols;
		stock::list < int32_t > packets;
		stock::list < stock::list < uint32_t > > counts;
		stock::list < stock::list < int32_t > > whole;
		stock::list < float > block;
		stock::list < float > spectrum;
		stock::list < float > curve;
		stock::list < int32_t > woven;
		stock::list < int32_t > classes;

	};

	bool encoding_ogg ( const clip& from, int32_t quality, stock::list < uint8_t >& out );

	bool encoding_start ( vorbis_encoder& at, const clip& from, int32_t quality );

	void encoding_floor ( vorbis_encoder& at, int32_t kind );

	void encoding_books ( vorbis_encoder& at );

	int32_t encoding_cut ( int32_t quality );

	void encoding_blocks ( vorbis_encoder& at );

	void encoding_attacks ( const clip& from, stock::list < bool >& out );

	void encoding_raw ( vorbis_encoder& at, uint32_t value, int32_t count );

	void encoding_symbol ( vorbis_encoder& at, int32_t book, int32_t entry );

	void encoding_packet ( vorbis_encoder& at, int32_t index );

	bool encoding_channel ( vorbis_encoder& at, int32_t index, int32_t channel, vorbis_floor_data& data );

	void encoding_fit ( const vorbis_encoder& at, int32_t kind, vorbis_floor_data& data );

	void encoding_floor_symbols ( vorbis_encoder& at, int32_t kind, const vorbis_floor_data& data );

	void encoding_couple ( stock::list < int32_t >& first, stock::list < int32_t >& second, int32_t half );

	void encoding_residue ( vorbis_encoder& at, int32_t kind );

	int32_t encoding_class ( const int32_t* values );

	void encoding_values ( vorbis_encoder& at, int32_t spread, int32_t* values );

	void encoding_comment ( vorbis_sink& to, const char* name, int32_t value );

	void encoding_heads ( const vorbis_encoder& at, vorbis_sink ( &heads ) [ 3 ] );

	void encoding_write ( const vorbis_encoder& at, stock::list < uint8_t >& out );

}