#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "stock/math/vectors/vectors.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/strings/text/text.h"
#include "physics/soft/tearing/tearing.h"

#define TAKES_MAGIC 0x656b6174u
#define TAKES_VERSION 1
#define TAKES_HEAD_BYTES 12
#define TAKES_FILE_MOST 268435456
#define TAKES_TICKS_MOST 216000
#define TAKES_TRACKS_MOST 65536
#define TAKES_GAP_MOST 128
#define TAKES_NEAR 0.0002f
#define TAKES_TURNED 0.0005f
#define TAKES_STEPS 65535.0f
#define TAKES_MASK_WORDS 8

namespace physics {

	struct take_key {

		int32_t tick = 0;
		stock::vector3 position;
		stock::quaternion rotation;

	};

	struct take_mask {

		int32_t tick = 0;
		uint32_t held [ TAKES_MASK_WORDS ] = { };

	};

	struct take_body {

		stock::text path;
		int32_t from = -1;
		int32_t born = 0;
		int32_t gone = 0;
		bool moves = false;
		stock::vector3 hit;
		stock::vector3 middle;
		stock::list < take_key > keys;
		stock::list < take_mask > masks;

	};

	struct take_rip {

		int32_t tick = 0;
		int32_t splits = 0;
		int32_t tears = 0;

	};

	struct take_frame {

		int32_t tick = 0;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct take_soft {

		stock::text path;
		stock::vector3 least;
		stock::vector3 size;
		soft_rips rips;
		stock::list < take_rip > torn;
		stock::list < take_frame > frames;
		stock::list < uint16_t > values;

	};

	struct take {

		double step = 0.0;
		int32_t ticks = 0;
		stock::list < take_body > bodies;
		stock::list < take_soft > softs;

	};

	struct take_rough {

		stock::list < take_frame > frames;
		stock::list < stock::vector3 > points;

	};

	double takes_seconds ( const take& of );

	void takes_thin ( stock::list < take_key >& keys );

	bool takes_between ( const stock::list < take_key >& keys, int32_t from, int32_t to );

	void takes_settle ( const take_rough& from, take_soft& out );

	bool takes_pose ( const take_body& of, double tick, stock::vector3& position, stock::quaternion& rotation );

	const take_mask* takes_mask ( const take_body& of, double tick );

	const take_rip* takes_rip ( const take_soft& of, double tick );

	void takes_points ( const take_soft& of, double tick, stock::list < stock::vector3 >& out );

	stock::vector3 takes_point ( const take_soft& of, const take_frame& in, int32_t point );

	int32_t takes_at ( const auto& rows, double tick ) {

		int32_t low = 0;
		int32_t high = rows.count ( );

		while ( low < high ) {

			int32_t middle = ( low + high ) / 2;

			if ( static_cast < double > ( rows [ middle ].tick ) <= tick )
				low = middle + 1;
			else
				high = middle;

		}

		return low - 1;

	}

	bool takes_write ( const take& from, stock::list < uint8_t >& out );

	bool takes_read ( const uint8_t* bytes, int64_t size, take& out, stock::text& why );

	void takes_write_body ( const take_body& from, stock::pack_writer& out );

	bool takes_read_body ( stock::pack_reader& in, const take& of, take_body& out );

	void takes_write_soft ( const take_soft& from, stock::pack_writer& out );

	bool takes_read_soft ( stock::pack_reader& in, const take& of, take_soft& out );

	void takes_write_vector ( stock::vector3 from, stock::pack_writer& out );

	stock::vector3 takes_read_vector ( stock::pack_reader& in );

	void takes_write_text ( const stock::text& from, stock::pack_writer& out );

	bool takes_read_text ( stock::pack_reader& in, stock::text& out );

	bool takes_read_count ( stock::pack_reader& in, int32_t most, int32_t& out );

}