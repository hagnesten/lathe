#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "films/files/packets/packets.h"
#include "films/frame/frame.h"
#include "films/vp9/decoding/decoding.h"
#include "jobs/pool/pool.h"
#include "sound/sources/supply/supply.h"

#define CODED_SPACE_RGB 7
#define CODED_LINES_SHARP 720

namespace films {

	struct coded_reader {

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

	bool coded_open ( coded_reader& to, const sound::supply& from, jobs::pool& on, frame_shape& shape, stock::list < double >& starts, double& length, stock::text& why );

	void coded_close ( coded_reader& of );

	bool coded_read ( coded_reader& of, const sound::supply& from, int32_t which, jobs::pool& on, frame& out, stock::text& why );

	void coded_restart ( coded_reader& of, int32_t packet );

	const vp9_picture* coded_step ( coded_reader& of, const sound::supply& from, const track_packet& one, jobs::pool& on, stock::text& why );

	frame_shape coded_shape ( const track& of, const vp9_picture& from );

	void coded_take ( coded_reader& of, const vp9_picture& from, const vp9_picture* clear );

	void coded_plane ( const vp9_picture& from, int32_t plane, frame_plane& to );

	void coded_colors ( coded_reader& of, const vp9_picture& from );

}