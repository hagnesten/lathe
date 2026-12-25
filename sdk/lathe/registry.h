#pragma once

#include "basics.h"
#include "placement.h"
#include "physics.h"

namespace lathe {

	struct context {

		const engine* calls = nullptr;
		void* self = nullptr;
		uint32_t position = 0;

	};

	struct field_info {

		const char* name = "";
		field_kind kind = field_kind::INT32;
		int32_t offset = 0;
		int32_t count = 1;
		int32_t record = -1;
		const char* was = "";
		uint8_t replicate = 0;
		float step = 0.0f;
		const char* choices = "";
		field_kind item = field_kind::BUFFER;
		int32_t item_record = -1;
		bool keyed = false;
		double least = 0.0;
		double most = 0.0;
		const char* unit = "";
		const char* tip = "";
		const char* object = "";
		bool hidden = false;
		bool unsaved = false;
		bool translated = false;
		bool typed = false;

	};

	struct older {

		int32_t version = 1;
		double ( *ask ) ( const void* self, const char* field, int32_t index, bool* has ) = nullptr;
		const void* self = nullptr;

		bool has ( const char* field, int32_t index = 0 ) const {

			bool found = false;

			ask ( self, field, index, &found );

			return found;

		}

		double number ( const char* field, double otherwise = 0.0, int32_t index = 0 ) const {

			bool found = false;
			double value = ask ( self, field, index, &found );

			return found ? value : otherwise;

		}

		bool truth ( const char* field, bool otherwise = false, int32_t index = 0 ) const {

			return number ( field, otherwise ? 1.0 : 0.0, index ) != 0.0;

		}

	};

	struct type_info {

		const char* name = "";
		int32_t size = 0;
		int32_t align = 1;
		type_role role = type_role::COMPONENT;
		type_clock clock = type_clock::TICK;
		bool interpolated = false;
		const field_info* fields = nullptr;
		int32_t field_count = 0;
		const void* defaults = nullptr;
		bool replicated = false;
		net_flow flow = net_flow::NONE;
		bool unreliable = false;
		bool guessed = false;
		const char* needs = nullptr;
		const char* rows = nullptr;
		const char* was = nullptr;
		int32_t version = 1;
		void ( *upgrade ) ( const older& from, void* now ) = nullptr;
		type_told told = type_told::NOTHING;
		int32_t of = -1;
		const char* typed = nullptr;

	};

	struct query_info {

		const int32_t* types = nullptr;
		const access* accesses = nullptr;
		int32_t count = 0;

	};

	struct system_info {

		const char* name = "";
		phase when = phase::TICK;
		void ( *run ) ( context& at ) = nullptr;
		const int32_t* reads = nullptr;
		int32_t read_count = 0;
		const int32_t* writes = nullptr;
		int32_t write_count = 0;
		const char* const* before = nullptr;
		int32_t before_count = 0;
		const char* const* after = nullptr;
		int32_t after_count = 0;
		const query_info* queries = nullptr;
		int32_t query_count = 0;
		bool ahead = false;
		bool parallel = false;
		bool ordered = false;
		bool always = false;
		bool keeps = false;
		const char* scene = nullptr;

	};

	struct sound_span {

		float* const* samples = nullptr;
		int32_t channels = 1;
		int32_t frames = 0;
		float rate = 48000.0f;
		int64_t frame = 0;
		bool ended = false;

	};

	struct block_setting {

		const char* name = "";
		int32_t offset = 0;
		float least = 0.0f;
		float most = 1.0f;

	};

	struct block_info {

		const char* name = "";
		int32_t size = 0;
		int32_t align = 1;
		int32_t channels = 1;
		const void* defaults = nullptr;
		void ( *run ) ( void* self, sound_span& span ) = nullptr;
		const block_setting* settings = nullptr;
		int32_t setting_count = 0;

	};

	struct registry {
		const engine* calls = nullptr;
		void* self = nullptr;

	};

}