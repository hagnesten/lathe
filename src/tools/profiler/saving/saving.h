#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "tools/profiler/frames/frames.h"

#define PROFILE_MAGIC "LPROFILE"
#define PROFILE_VERSION 5u
#define SAVING_HEADER 32
#define SAVING_NAME_MOST 1024
#define SAVING_NAMES_MOST 65536
#define SAVING_LANES_MOST 4096
#define SAVING_MARKS_MOST 1000000
#define SAVING_PASSES_MOST 4096
#define SAVING_DEPTH_MOST 64
#define SAVING_MARK_BYTES 40
#define SAVING_PASS_BYTES 24
#define SAVING_LEVELS_MOST 64
#define SAVING_LEVEL_BYTES 8
#define SAVING_FRAME_BYTES ( 144 + static_cast < int32_t > ( tools::profile_left::COUNT ) * 8 )
#define PROFILE_EXTENSION ".profile"
#define SAVING_FILE_MOST 1073741824ll

namespace tools {

	struct saving_reader {

		const uint8_t* at = nullptr;
		int64_t left = 0;
		bool short_read = false;

		uint8_t u8 ( );

		uint16_t u16 ( );

		uint32_t u32 ( );

		uint64_t u64 ( );

		int64_t i64 ( );

		bool text ( stock::text& out, stock::text& why, const char* what );

	};

	void saving_u16 ( stock::list < uint8_t >& out, uint16_t value );

	void saving_u32 ( stock::list < uint8_t >& out, uint32_t value );

	void saving_u64 ( stock::list < uint8_t >& out, uint64_t value );

	void saving_text ( stock::list < uint8_t >& out, const stock::text& value );

	void saving_write ( const profile_capture& from, stock::list < uint8_t >& out );

	void saving_write_frame ( const profile_frame& one, int32_t tags, stock::list < uint8_t >& out );

	bool saving_whole ( const uint8_t* bytes, int64_t size, stock::text& why );

	bool saving_read ( const uint8_t* bytes, int64_t size, profile_capture& into, stock::text& why );

	bool saving_read_names ( saving_reader& in, profile_capture& into, uint32_t names, uint32_t lanes, stock::text& why );

	bool saving_read_frame ( saving_reader& in, profile_capture& into, int32_t index, int32_t names, int32_t lanes, uint64_t& last, stock::text& why );

	bool saving_read_counts ( saving_reader& in, profile_frame& frame, int32_t index, uint64_t last, stock::text& why );

	bool saving_read_marks ( saving_reader& in, profile_frame& frame, int32_t index, int32_t names, int32_t lanes, stock::text& why );

	bool saving_read_passes ( saving_reader& in, profile_frame& frame, int32_t index, int32_t names, stock::text& why );

	bool saving_read_levels ( saving_reader& in, profile_frame& frame, int32_t index, int32_t names, stock::text& why );

	bool saving_save ( const profile_capture& from, const stock::text& path, stock::text& why );

	bool saving_open ( const stock::text& path, profile_capture& into, stock::text& why );

	void saving_seal ( stock::list < uint8_t >& bytes );

}