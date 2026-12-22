#pragma once

#include "tests/suite/suite.h"
#include "code/compile/link/coff/coff.h"

#define NOTED_PROCESS 0x4C41
#define NOTED_NAME 400

namespace tests {

	struct noted_symbol {

		uint32_t size = 88;
		uint32_t type = 0;
		uint64_t reserved [ 2 ] = { };
		uint32_t index = 0;
		uint32_t bytes = 0;
		uint64_t base = 0;
		uint32_t flags = 0;
		uint64_t value = 0;
		uint64_t address = 0;
		uint32_t reg = 0;
		uint32_t scope = 0;
		uint32_t tag = 0;
		uint32_t name_size = 0;
		uint32_t most = NOTED_NAME;
		char name [ NOTED_NAME ] = { };

	};

	struct noted_line {

		uint32_t size = sizeof ( noted_line );
		void* key = nullptr;
		uint32_t line = 0;
		char* file = nullptr;
		uint64_t address = 0;

	};

	struct noted_frame {

		uint64_t at = 0;
		uint64_t rest [ 15 ] = { };

	};

	struct noted_reader {

		int32_t ( *start ) ( void*, const char*, int32_t ) = nullptr;
		int32_t ( *stop ) ( void* ) = nullptr;
		uint64_t ( *load ) ( void*, void*, const char*, const char*, uint64_t, uint32_t, void*, uint32_t ) = nullptr;
		int32_t ( *from_address ) ( void*, uint64_t, uint64_t*, noted_symbol* ) = nullptr;
		int32_t ( *from_name ) ( void*, const char*, noted_symbol* ) = nullptr;
		int32_t ( *type_from_name ) ( void*, uint64_t, const char*, noted_symbol* ) = nullptr;
		int32_t ( *line_of ) ( void*, uint64_t, uint32_t*, noted_line* ) = nullptr;
		int32_t ( *address_of ) ( void*, const char*, const char*, uint32_t, int32_t*, noted_line* ) = nullptr;
		int32_t ( *enter ) ( void*, noted_frame*, void* ) = nullptr;
		int32_t ( *digest_of ) ( void*, uint64_t, const char*, uint32_t*, uint8_t*, uint32_t, uint32_t* ) = nullptr;
		int32_t ( *each ) ( void*, uint64_t, const char*, int32_t ( * ) ( noted_symbol*, uint32_t, void* ), void* ) = nullptr;

	};

	struct noted_look {

		const noted_reader* reader = nullptr;
		check* report = nullptr;
		stock::list < noted_symbol > locals;
		int32_t looks = 0;

	};

	bool windows_note_compile ( const char* letters, bool debug, bool optimize, code::coff_object& out, check& report );

	bool windows_note_link ( const code::coff_object& object, stock::list < uint8_t >& image, stock::list < uint8_t >& notes, check& report );

	bool windows_note_reader ( void* library, noted_reader& out );

	int32_t windows_note_local ( noted_symbol* one, uint32_t size, void* given );

	void windows_note_look ( void* one, void* given );

	void windows_notes_know_their_sources ( check& report );

	void windows_notes_map_code_to_lines ( check& report );

	void windows_notes_leave_the_code_alone ( check& report );

	void windows_notes_belong_to_their_image ( check& report );

	void windows_notes_survive_damage ( check& report );

	void windows_notes_lead_a_debugger ( check& report );

	void windows_note_tests ( suite& into );

}