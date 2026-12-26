#pragma once

#include "code/compile/front/unit/unit.h"

#define READ_EXPORT 0x01
#define READ_NO_BUILTIN 0x02
#define READ_NO_INLINE 0x04
#define READ_INLINE 0x08
#define READ_IMPORT 0x10
#define READ_NAKED 0x20
#define READ_PACKED 0x40
#define READ_USED 0x80
#define READ_ALLOCATOR 0x100
#define READ_ANY_COPY 0x200
#define READ_OVERLAPS 0x400
#define READ_LANES 0x800
#define READ_ATTRIBUTE_COUNT 11
#define READ_MOST_ALIGN 8192
#define READ_LAST_ORDER 65535

namespace code {

	struct attribute_name {

		const char* name = "";
		uint16_t flag = 0;

	};

	struct attribute_set {

		uint16_t flags = 0;
		int32_t align = 0;
		int32_t place = -1;
		int32_t uuid = -1;
		int32_t vector = 0;
		int32_t mode = -1;
		int32_t tags = -1;
		stock::text section;
		stock::text alias;
		int32_t starts = -1;
		int32_t ends = -1;
		int32_t cleanup = -1;
		bool weak = false;

	};

	extern const attribute_name read_attribute_names [ READ_ATTRIBUTE_COUNT ];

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

	void read_warning ( translation& t, int32_t token, const stock::writer& message );

	void read_note ( translation& t, int32_t token, const char* message );

	void read_note ( translation& t, int32_t token, const stock::writer& message );

	void read_aloud ( translation& t, quiet_state& out );

	void read_quiet_again ( translation& t, const quiet_state& from );

	bool read_failed ( const translation& t );

	bool read_step ( translation& t );

	bool read_enter ( translation& t );

	void read_leave ( translation& t );

	void read_skip_balanced ( translation& t );

	void read_skip_body ( translation& t );

	void read_skip_to ( translation& t, const char* mark );

	void read_skip_statement ( translation& t );

	attribute_set read_attributes ( translation& t );

	attribute_set read_skip_attributes ( translation& t );

	void read_attribute_list ( translation& t, attribute_set& out );

	int32_t read_order ( translation& t );

	int32_t read_vector_size ( translation& t );

	int32_t read_tags ( translation& t );

	int64_t read_one_alignment ( translation& t, bool takes_type );

	int32_t read_alignment ( translation& t, bool takes_type );

	void read_join ( attribute_set& into, const attribute_set& from );

	int32_t read_asked_align ( translation& t, int32_t natural, const attribute_set& marks );

	bool read_names_value ( const translation& t, int32_t at );

	bool read_names_template ( const translation& t, int32_t at );

	int32_t read_element_end ( const translation& t, int32_t from, bool angle );

	int32_t read_element_end ( const translation& t, int32_t from, bool angle, int32_t& angles );

	int32_t read_close_of ( const translation& t, int32_t open );

	int32_t read_angle_close ( const translation& t, int32_t open );

}