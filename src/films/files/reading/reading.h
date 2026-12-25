#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/fetching/distant/distant.h"
#include "films/files/coded/coded.h"
#include "films/files/plain/plain.h"
#include "films/files/reel/reel.h"
#include "films/files/voicing/voicing.h"
#include "films/frame/frame.h"
#include "films/listing/showing/showing.h"
#include "image/aseprite/reading/reading.h"
#include "jobs/pool/pool.h"
#include "sound/sources/supply/supply.h"
#include "sound/sources/wav_feed/wav_feed.h"

#define READING_PICTURE_RATE 24.0
#define READING_PICTURE_MOST 268435456ll
#define READING_DIGITS_MOST 9
#define READING_ROUNDED 0.00051

namespace films {

	enum class reader_kind : uint8_t {

		NONE,
		REEL,
		PLAIN,
		PICTURES,
		MOVING,
		CODED,
		LISTED

	};

	struct reader_window {

		const sound::supply* of = nullptr;
		int64_t at = 0;
		int64_t size = 0;

	};

	struct reader {

		reader_kind kind = reader_kind::NONE;
		sound::supply file;
		content::distant_hold* away = nullptr;
		stock::text path;
		frame_shape shape;
		int32_t frames = 0;
		double rate = 0.0;
		double length = 0.0;
		stock::list < double > starts;
		reel_reader reel;
		plain_reader plain;
		image::aseprite_file moving;
		coded_reader coded;
		showing* listed = nullptr;
		voicing voice;
		stock::text unheard;
		stock::text before;
		stock::text after;
		int32_t digits = 0;
		int32_t first = 0;
		reader_window window;
		sound::supply heard;
		sound::wav_feed wave;
		int32_t channels = 0;
		int32_t sample_rate = 0;
		int64_t samples = 0;

		reader ( ) = default;

		reader ( const reader& ) = delete;

		reader& operator = ( const reader& ) = delete;

		~reader ( );

	};

	bool reader_open ( reader& to, const stock::text& path, double rate, stock::text& why, bool early = false, const stock::atomic < int32_t >* stop = nullptr );

	bool reader_open_file ( reader& to, bool early, const stock::atomic < int32_t >* stop, stock::text& why );

	bool reader_open_away ( reader& to, const stock::atomic < int32_t >* stop, stock::text& why );

	bool reader_open_coded ( reader& to, bool early, stock::text& why );

	bool reader_open_listed ( reader& to, const stock::atomic < int32_t >* stop, stock::text& why );

	bool reader_open_moving ( reader& to, stock::text& why );

	bool reader_open_pictures ( reader& to, double rate, stock::text& why );

	bool reader_open_sound ( reader& to, int64_t at, int64_t size, stock::text& why );

	bool reader_open_wave ( reader& to, stock::text& why );

	void reader_close ( reader& of );

	void reader_leave ( reader& of );

	void reader_finest ( reader& of );

	bool reader_grows ( const reader& of );

	stock::text reader_picture ( const reader& of, int32_t which );

	bool reader_paint ( reader& of, const uint8_t* rgba, int32_t width, int32_t height, frame& out, stock::text& why );

	bool reader_picture_load ( const stock::text& path, int32_t& width, int32_t& height, bool& alpha, stock::list < uint8_t >& rgba, stock::text& why );

	bool reader_read ( reader& of, int32_t which, jobs::pool& on, frame& out, stock::text& why );

	bool reader_tiled ( const reader& of );

	bool reader_read_part ( reader& of, int32_t which, const reel_part& part, jobs::pool& on, frame& out, stock::text& why );

	int32_t reader_at ( const reader& of, double time );

	double reader_time ( const reader& of, int32_t which );

	int32_t reader_sound ( reader& of, int64_t from, float* const* planes, int32_t count );

	os::file_error reader_window_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got );

	bool reader_supply ( const stock::text& path, sound::supply& out, stock::text& why );

	void reader_supply_drop ( void* given );

	os::file_error reader_supply_read ( void* given, int64_t offset, void* into, int64_t size, int64_t& got );

	bool reader_poster ( const stock::text& path, int32_t& width, int32_t& height, stock::list < uint8_t >& rgba );

}