#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "gpu/resources/resources.h"
#include "gpu/device/device.h"
#include "graphics/batches/batches.h"
#include "graphics/instances/instances.h"
#include "graphics/standing/standing.h"
#include "graphics/eclipsing/steps/steps.h"
#include "graphics/eclipsing/pyramids/pyramids.h"

#define SIFT_GROUP 64
#define SIFT_PUSH_BYTES 48
#define SIFT_ARGS_BYTES 20
#define SIFT_TABLES_MOST 4
#define SIFT_SAMPLES_MOST 10
#define SIFT_COUNTS 16
#define SIFT_WALL 0x80000000u
#define SIFT_SHOWN_AT 8

namespace graphics {

	extern const char* const sift_push_source;

	extern const char* const sift_look_source;

	extern const char* const sift_first_source;

	extern const char* const sift_screen_source;

	extern const char* const sift_second_source;

	extern const char* const sift_before_source;

	extern const char* const sift_gather_source;

	extern const char* const sift_again_source;

	extern const char* const sift_total_source;

	extern const char* const sift_share_source;

	extern const char* const sift_place_source;

	extern const char* const sift_write_source;

	extern const char* const sift_copy_source;

	enum class sift_part : int32_t {

		FIRST,
		ADDED,
		ALL,
		NEARBY,
		COUNT

	};

	enum class sift_step : int32_t {

		FIRST,
		SECOND,
		GATHER,
		GATHER_AGAIN,
		TOTAL,
		SHARE,
		PLACE,
		WRITE,
		COPY,
		COUNT

	};

	enum class sift_count : int32_t {

		WHOLE,
		LAYERS,
		VIEW,
		SMALL,
		BEHIND,
		DRAWN,
		TRIANGLES,
		SPARED,
		DEEP,
		NEARBY,
		COUNT

	};

	struct sift_maker {

		const char* entry = "";
		const char* parts [ 3 ] = { };
		const char* const* names = nullptr;
		int32_t count = 0;

	};

	struct sift_family {

		uint32_t start = 0;
		uint32_t end = 0;
		uint32_t round = 0;
		uint32_t single = 0;
		uint32_t first_index [ 4 ] = { };
		uint32_t index_count [ 4 ] = { };
		uint32_t place [ 4 ] = { };
		float low [ 4 ] = { };
		float high [ 4 ] = { };

	};

	static_assert ( sizeof ( sift_family ) == 96, "a family is read as six uint4 by the shaders" );

	struct sift_knobs {

		float matrix [ 16 ] = { };
		float planes [ BATCH_PLANES ] [ 4 ] = { };
		float eye [ 3 ] = { };
		float reach = 0.0f;
		float origin [ 4 ] = { };
		float left [ 4 ] = { };
		float slack [ 4 ] = { };
		float flatness [ 4 ] = { };
		float width = 0.0f;
		float height = 0.0f;
		uint32_t levels = 0;
		uint32_t samples = 0;
		uint32_t sees = 0;
		uint32_t rows = 0;
		uint32_t fresh = 0;
		uint32_t spare = 0;
		float points [ SIFT_SAMPLES_MOST ] [ 2 ] = { };
		uint32_t pyramid [ PYRAMID_LEVELS_MOST ] [ 4 ] = { };

	};

	static_assert ( sizeof ( sift_knobs ) == 560, "the knobs are read as float4 by the shaders" );

	struct sift_spot {

		float radius = 0.0f;
		uint32_t layer = 0;

	};

	struct sift_entry {

		uint32_t row = 0;
		uint32_t family = 0;

	};

	struct sift_run {

		int32_t material = -1;
		int32_t first = 0;
		int32_t count = 0;
		bool wall = false;

	};

	struct sift_table {

		uint64_t batch = 0;
		uint64_t frame = 0;
		uint64_t key = 0;
		uint64_t groups = 0;
		bool stale = true;
		int32_t used = 0;
		int32_t rooms = 0;
		int32_t rows = 0;
		int32_t draws = 0;
		int32_t packed = 0;
		stock::list < uint64_t > sent;
		stock::list < uint32_t > kinds;
		stock::list < sift_family > families;
		stock::list < sift_run > runs;
		eclipse_bound rows_from;
		eclipse_bound spots_from;
		eclipse_bound order_from;
		eclipse_bound about_from;
		gpu::buffer spots;
		gpu::buffer order;
		gpu::buffer about;
		int64_t spots_room = 0;
		int64_t order_room = 0;
		int64_t about_room = 0;

	};

	struct sift_view {

		uint64_t batch = 0;
		int32_t rows = 0;
		int32_t draws = 0;
		int32_t samples = 0;
		bool nearby = false;
		bool fresh = true;
		const sift_table* table = nullptr;
		gpu::buffer marks;
		gpu::buffer sums;
		gpu::buffer args;
		gpu::buffer list;
		gpu::buffer shown;
		gpu::buffer counts;
		gpu::buffer back;
		int64_t marks_room = 0;
		int64_t sums_room = 0;
		int64_t args_room = 0;
		int64_t list_room = 0;
		int64_t shown_room = 0;
		int64_t counts_room = 0;
		int64_t knobs_at = 0;
		uint64_t asked = 0;
		bool waiting = false;
		uint32_t told [ SIFT_COUNTS ] = { };
		const pyramid_picture* pyramid = nullptr;

	};

	struct sift_look {

		const float* matrix = nullptr;
		const float* eye = nullptr;
		const double* origin = nullptr;
		float pixels_high = 0.0f;
		float reach = 0.0f;
		uint32_t sees = BATCH_LAYERS_ALL;
		int32_t width = 0;
		int32_t height = 0;
		int32_t samples = 1;

	};

	struct sift_state {

		gpu::device on;
		eclipse_step steps [ static_cast < int32_t > ( sift_step::COUNT ) ];
		instance_memory knobs;
		sift_table tables [ SIFT_TABLES_MOST ];
		stock::list < sift_spot > sending;
		stock::list < sift_entry > order;
		stock::list < int32_t > buckets;

	};

	bool sifting_usable ( gpu::device on );

	bool sifting_begin ( sift_state& state, gpu::device on, stock::text& problem );

	void sifting_end ( sift_state& state );

	void sifting_drop ( gpu::device on, sift_view& of );

	sift_table* sifting_table_find ( sift_state& state, const solid_batch& of );

	bool sifting_spots ( sift_state& state, gpu::commands list, sift_table& table, const solid_batch& of );

	uint64_t sifting_groups ( const stock::list < bool >& kept, const stock::list < bool >& merged );

	bool sifting_order ( sift_state& state, gpu::commands list, sift_table& table, const solid_batch& of, const solid_set& solids, const stock::list < bool >& kept, const stock::list < bool >& merged, const stock::list < bool >& walls );

	int32_t sifting_points ( int32_t samples, float out [ SIFT_SAMPLES_MOST ] [ 2 ] );

	void sifting_knobs ( const sift_look& look, const pyramid_picture* pyramid, sift_knobs& knobs );

	bool sifting_ready ( sift_state& state, sift_view& into, const sift_table& table, uint64_t serial, int32_t rooms, const sift_look& look, const pyramid_picture* pyramid );

	bool sifting_run ( sift_state& state, gpu::commands list, sift_view& into, sift_step step, sift_part part, int32_t groups );

	bool sifting_gather ( sift_state& state, gpu::commands list, sift_view& into, sift_part part );

	bool sifting_copy ( sift_state& state, gpu::commands list, sift_view& into, sift_part part, const eclipse_bound& made, gpu::buffer placed );

	bool sifting_first ( sift_state& state, gpu::commands list, sift_view& into );

	bool sifting_second ( sift_state& state, gpu::commands list, sift_view& into, bool nearby );

	void sifting_told ( gpu::device on, gpu::commands list, sift_view& into );

	bool sifting_draw ( gpu::device on, gpu::commands list, const sift_view& from, const standing_view& view, const standing_store& store, const float* constants, sift_part part, bool noted = false );

}