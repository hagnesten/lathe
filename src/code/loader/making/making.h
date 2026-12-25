#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "content/asking/asking.h"
#include "models/model/model.h"
#include "sdk/lathe/lathe.h"

#define MAKING_NOTES_MOST 100
#define MAKING_WORDS_MOST 1024
#define MAKING_DATA_MOST 0x40000000
#define MAKING_SAMPLES_MOST 268435456ll

namespace code {

	struct making_state {

		lathe::import_kind kind = lathe::import_kind::DATA;
		stock::list < uint8_t >* out = nullptr;
		models::model shape;
		stock::text why;
		bool given = false;
		bool failed = false;

	};

	extern const lathe::import_calls making_calls;

	const char* making_kind_name ( lathe::import_kind kind );

	bool making_run ( void* run, const stock::text& name, const stock::list < uint8_t >& bytes, stock::list < uint8_t >& out, stock::text& why, lathe::import_kind kind );

	template < lathe::import_kind kind >
	bool making_run_as ( void* run, const stock::text& name, const stock::list < uint8_t >& bytes, stock::list < uint8_t >& out, stock::text& why ) {

		return making_run ( run, name, bytes, out, why, kind );

	}

	void making_refuse ( making_state& state, const char* words );

	bool making_takes ( making_state& state, lathe::import_kind kind );

	void making_picture ( void* self, int32_t width, int32_t height, const uint8_t* pixels, const float* light );

	void making_mesh ( void* self, const lathe::import_mesh* one );

	bool making_mesh_fits ( making_state& state, const lathe::import_mesh& one );

	int32_t making_image ( making_state& state, const char* name );

	void making_sound ( void* self, int32_t channels, int32_t rate, const float* samples, int64_t frames );

	void making_data ( void* self, const void* bytes, int64_t size );

	void making_fail ( void* self, const char* words, int32_t line );

	int32_t making_number ( const char* letters, int32_t size, double* out );

	void making_check ( void* run, const stock::text& name, const stock::list < uint8_t >& bytes, stock::list < content::asked_note >& out );

	void making_say ( void* self, const char* words, int32_t line );

}