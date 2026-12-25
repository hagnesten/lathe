#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "films/frame/frame.h"
#include "sound/sources/supply/supply.h"

#define FILM_PACKETS_WINDOW 65536
#define FILM_PACKETS_MOST 16777216
#define FILM_PACKETS_SIZE_MOST 268435456
#define FILM_PACKETS_SETUP_MOST 16777216
#define FILM_PACKETS_TIME_MOST 1.0e7
#define FILM_PACKETS_READ "Lathe reads H.264, H.265, VP8, VP9 and AV1"

namespace films {

	enum class track_codec : uint8_t {

		NONE,
		VP8,
		VP9,
		AV1,
		AVC,
		HEVC,
		OPUS,
		VORBIS,
		WHOLE,
		OTHER

	};

	struct track_packet {

		int64_t at = 0;
		int64_t clear_at = 0;
		double time = 0.0;
		int32_t size = 0;
		int32_t clear_size = 0;
		bool key = false;
		bool hidden = false;

	};

	struct track {

		int64_t number = 0;
		track_codec codec = track_codec::NONE;
		stock::text name;
		bool picture = false;
		bool heard = false;
		bool clear = false;
		bool sealed = false;
		bool matrix_known = false;
		bool range_known = false;
		frame_matrix matrix = frame_matrix::BT709;
		bool wide = false;
		int32_t width = 0;
		int32_t height = 0;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		int32_t bits = 0;
		bool real = false;
		bool big = false;
		int64_t delay = 0;
		stock::list < uint8_t > setup;
		stock::list < track_packet > packets;
		int32_t settled = 0;
		double before = 0.0;

		bool read ( ) const;

		bool mixed ( ) const;

	};

	struct track_window {

		const sound::supply* from = nullptr;
		int64_t size = 0;
		int64_t at = 0;
		int64_t held = 0;
		stock::list < uint8_t > bytes;

	};

	struct track_set {

		stock::list < track > tracks;
		double length = 0.0;
		double first = 0.0;
		bool begun = false;

	};

	bool packets_window ( track_window& to, const sound::supply& from );

	const uint8_t* packets_look ( track_window& from, int64_t at, int32_t size );

	bool packets_load ( const sound::supply& from, int64_t at, int64_t size, stock::list < uint8_t >& out );

	uint64_t packets_big ( const uint8_t* bytes, int32_t size );

	bool packets_add ( track& to, const track_packet& one );

	void packets_settle ( track_set& of );

	const track* packets_picture ( const track_set& of );

	const track* packets_heard ( const track_set& of );

	const track* packets_unread ( const track_set& of );

	const char* packets_known ( const char* code );

}