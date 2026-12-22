#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "films/files/boxes/boxes.h"
#include "films/files/ivf/ivf.h"
#include "films/files/matroska/matroska.h"
#include "films/files/packets/packets.h"
#include "films/frame/frame.h"
#include "films/vp9/decoding/decoding.h"
#include "jobs/pool/pool.h"
#include "sound/sources/supply/supply.h"

#define CODED_SPACE_RGB 7
#define CODED_LINES_SHARP 720
#define CODED_STEP 262144
#define CODED_EARLY_MOST 16777216

namespace films {

	enum class coded_box : uint8_t {

		IVF,
		BOXES,
		MATROSKA

	};

	struct coded_reader {

		coded_box in = coded_box::MATROSKA;
		ivf_reading ivf;
		box_reading boxes;
		matroska_reading matroska;
		int64_t reached = 0;
		int32_t indexed = 0;
		bool done = false;
		track_set set;
		const track* picture = nullptr;
		const track* heard = nullptr;
		vp9_decoder* decoder = nullptr;
		vp9_decoder* clear = nullptr;
		stock::list < int32_t > shown;
		int32_t next = 0;
		int32_t last = -1;
		int32_t damaged = 0;
		frame held;
		stock::list < uint8_t > bytes;
		stock::list < uint8_t > rgba;

		coded_reader ( ) = default;
		coded_reader ( const coded_reader& ) = delete;
		coded_reader& operator = ( const coded_reader& ) = delete;
		~coded_reader ( );

	};

	bool coded_is ( const uint8_t* bytes, int64_t size );

	bool coded_open ( coded_reader& to, const sound::supply& from, jobs::pool& on, bool early, frame_shape& shape, stock::list < double >& starts, double& length, stock::text& why );

	void coded_reach ( coded_reader& of );

	void coded_index ( coded_reader& of, stock::list < double >& starts );

	bool coded_enough ( const coded_reader& of );

	bool coded_more ( void* given );

	void coded_close ( coded_reader& of );

	bool coded_read ( coded_reader& of, const sound::supply& from, int32_t which, jobs::pool& on, frame& out, stock::text& why );

	void coded_restart ( coded_reader& of, int32_t packet );

	const vp9_picture* coded_step ( coded_reader& of, const sound::supply& from, const track_packet& one, jobs::pool& on, stock::text& why );

	frame_shape coded_shape ( const track& of, const vp9_picture& from );

	void coded_take ( coded_reader& of, const vp9_picture& from, const vp9_picture* clear );

	void coded_plane ( const vp9_picture& from, int32_t plane, frame_plane& to );

	void coded_colors ( coded_reader& of, const vp9_picture& from );

}