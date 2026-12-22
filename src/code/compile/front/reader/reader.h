#pragma once

#include "code/compile/front/unit/unit.h"

#define READ_EXPORT 0x01
#define READ_NO_BUILTIN 0x02
#define READ_NO_INLINE 0x04
#define READ_FORCE_INLINE 0x08
#define READ_IMPORT 0x10
#define READ_NAKED 0x20

namespace code {

	const piece& read_peek ( const translation& t, int32_t ahead = 0 );

	bool read_end ( const translation& t );

	bool read_is ( const translation& t, int32_t keyword, int32_t ahead = 0 );

	bool read_mark ( const translation& t, const char* mark, int32_t ahead = 0 );

	bool read_take ( translation& t, int32_t keyword );

	bool read_take_mark ( translation& t, const char* mark );

	bool read_expect ( translation& t, const char* mark );

	int32_t read_name ( translation& t );

	void read_problem ( translation& t, int32_t token, const char* message );

	void read_problem ( translation& t, int32_t token, const stock::writer& message );

	void read_note ( translation& t, int32_t token, const char* message );

	bool read_failed ( const translation& t );

	bool read_step ( translation& t );

	bool read_enter ( translation& t );

	void read_leave ( translation& t );

	void read_skip_balanced ( translation& t );

	void read_skip_to ( translation& t, const char* mark );

	void read_skip_statement ( translation& t );

	uint8_t read_attributes ( translation& t );

	int32_t read_element_end ( const translation& t, int32_t from, bool angle );

	int32_t read_close_of ( const translation& t, int32_t open );

	int32_t read_angle_close ( const translation& t, int32_t open );

	stock::text read_spelling ( const translation& t, int32_t token );

}