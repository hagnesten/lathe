#pragma once

#include "stock/containers/table/table.h"
#include "code/compile/debug/facts/facts.h"
#include "code/compile/link/coff/coff.h"

#define CODEVIEW_VERSION 4
#define CODEVIEW_FIRST_TYPE 0x1000
#define CODEVIEW_MOST_RECORD 0xFF00
#define CODEVIEW_MOST_NAME 4000
#define CODEVIEW_PRODUCER "Lathe"
#define CODEVIEW_COMMAND "lathe cc"

#define CODEVIEW_SYMBOLS 0xF1u
#define CODEVIEW_LINES 0xF2u
#define CODEVIEW_NAMES 0xF3u
#define CODEVIEW_FILES 0xF4u
#define CODEVIEW_NO_DIGEST 0
#define CODEVIEW_SHA256 3

#define CODEVIEW_VOID 0x03u
#define CODEVIEW_NATURAL_64 0x23u
#define CODEVIEW_POINTER_64 0x600u
#define CODEVIEW_TABLE_OF_BASES 0x674u

#define CODEVIEW_TABLE_SHAPE 0x000A
#define CODEVIEW_MODIFIER 0x1001
#define CODEVIEW_POINTER 0x1002
#define CODEVIEW_CALLABLE 0x1008
#define CODEVIEW_METHOD_TYPE 0x1009
#define CODEVIEW_ARGUMENTS 0x1201
#define CODEVIEW_MEMBERS 0x1203
#define CODEVIEW_BITS 0x1205
#define CODEVIEW_OVERLOADS 0x1206
#define CODEVIEW_BASE 0x1400
#define CODEVIEW_SHARED_BASE 0x1401
#define CODEVIEW_FAR_SHARED_BASE 0x1402
#define CODEVIEW_MORE_MEMBERS 0x1404
#define CODEVIEW_TABLE_POINTER 0x1409
#define CODEVIEW_NAMED_VALUE 0x1502
#define CODEVIEW_ARRAY 0x1503
#define CODEVIEW_CLASS 0x1504
#define CODEVIEW_STRUCT 0x1505
#define CODEVIEW_UNION 0x1506
#define CODEVIEW_CHOICE 0x1507
#define CODEVIEW_FIELD 0x150D
#define CODEVIEW_STATIC_FIELD 0x150E
#define CODEVIEW_OVERLOADED 0x150F
#define CODEVIEW_ONE_METHOD 0x1511
#define CODEVIEW_FUNCTION_ID 0x1601
#define CODEVIEW_METHOD_ID 0x1602
#define CODEVIEW_BUILD 0x1603
#define CODEVIEW_TEXT_ID 0x1605

#define CODEVIEW_NUMBER_32 0x8003
#define CODEVIEW_NUMBER_64 0x8009

#define CODEVIEW_IS_POINTER 0x1000Cu
#define CODEVIEW_IS_REFERENCE 0x1002Cu
#define CODEVIEW_IS_RVALUE 0x1008Cu
#define CODEVIEW_IS_FIELD_POINTER 0x4Cu
#define CODEVIEW_IS_METHOD_POINTER 0x6Cu
#define CODEVIEW_POINTER_SIZE_SHIFT 13
#define CODEVIEW_POINTER_VOLATILE 0x200u
#define CODEVIEW_POINTER_CONST 0x400u
#define CODEVIEW_CONST 1
#define CODEVIEW_VOLATILE 2

#define CODEVIEW_FORWARD 0x80
#define CODEVIEW_INSIDE_CODE 0x100
#define CODEVIEW_UNIQUE 0x200
#define CODEVIEW_METHOD_KIND 0x1C
#define CODEVIEW_CONSTRUCTS 2
#define CODEVIEW_VIRTUAL ( 1 << 2 )
#define CODEVIEW_STATIC ( 2 << 2 )
#define CODEVIEW_NEW_VIRTUAL ( 4 << 2 )
#define CODEVIEW_PURE ( 5 << 2 )
#define CODEVIEW_NEW_PURE ( 6 << 2 )

#define CODEVIEW_FRAME 0x1012
#define CODEVIEW_OBJECT_NAME 0x1101
#define CODEVIEW_BLOCK 0x1103
#define CODEVIEW_LOCAL_DATA 0x110C
#define CODEVIEW_GLOBAL_DATA 0x110D
#define CODEVIEW_FROM_REGISTER 0x1111
#define CODEVIEW_LOCAL_THREAD 0x1112
#define CODEVIEW_GLOBAL_THREAD 0x1113
#define CODEVIEW_COMPILER 0x113C
#define CODEVIEW_LOCAL 0x113E
#define CODEVIEW_LOCAL_FUNCTION 0x1146
#define CODEVIEW_GLOBAL_FUNCTION 0x1147
#define CODEVIEW_BUILD_INFO 0x114C
#define CODEVIEW_FUNCTION_END 0x114F
#define CODEVIEW_END 0x0006

#define CODEVIEW_LANGUAGE_CPP 1u
#define CODEVIEW_MACHINE_X64 0xD0
#define CODEVIEW_BASE_REGISTER 334
#define CODEVIEW_STACK_REGISTER 335
#define CODEVIEW_MACHINE_ARM64 0xF6
#define CODEVIEW_ARM_BASE_REGISTER 79
#define CODEVIEW_ARM_STACK_REGISTER 81
#define CODEVIEW_BASE_FRAME ( 2u << 14 | 2u << 16 )
#define CODEVIEW_STACK_FRAME ( 1u << 14 | 1u << 16 )
#define CODEVIEW_IS_PARAMETER 0x001
#define CODEVIEW_IS_GONE 0x100
#define CODEVIEW_STATEMENT 0x80000000u

namespace code {

	struct codeview_basic {

		const char* name;
		uint32_t number;

	};

	struct codeview_writing {

		const unit_facts* facts = nullptr;
		const generated_unit* code = nullptr;
		const ir_module* module = nullptr;
		bool based = false;
		const stock::list < int32_t >* placed = nullptr;
		coff_object* out = nullptr;
		stock::list < uint8_t > types;
		stock::table < stock::text, uint32_t > known;
		stock::list < uint32_t > type_at;
		stock::list < uint32_t > whole_at;
		stock::list < int32_t > waiting;
		stock::list < uint32_t > file_at;

	};

	void codeview_write ( const unit_facts& facts, const generated_unit& code, const ir_module& module, const stock::list < int32_t >& placed, coff_object& out );

	stock::text codeview_path ( const stock::text& folder, const stock::text& path );

	int32_t codeview_begin ( stock::list < uint8_t >& out, uint16_t kind );

	void codeview_end ( stock::list < uint8_t >& out, int32_t start );

	void codeview_pad ( stock::list < uint8_t >& out );

	void codeview_number ( stock::list < uint8_t >& out, int64_t value );

	void codeview_text ( stock::list < uint8_t >& out, const char* letters );

	uint32_t codeview_add ( codeview_writing& w, stock::list < uint8_t >& record );

	stock::text codeview_named ( const codeview_writing& w, int32_t space, const stock::text& name );

	int64_t codeview_size ( const codeview_writing& w, int32_t index );

	uint32_t codeview_type ( codeview_writing& w, int32_t index );

	uint32_t codeview_whole ( codeview_writing& w, int32_t index );

	uint32_t codeview_plain ( const fact_type& one );

	uint32_t codeview_qualified ( codeview_writing& w, int32_t index );

	uint32_t codeview_pointer ( codeview_writing& w, const fact_type& one, uint32_t qualifiers );

	uint32_t codeview_member_pointer ( codeview_writing& w, const fact_type& one );

	uint32_t codeview_arguments ( codeview_writing& w, const fact_type& one );

	uint32_t codeview_callable ( codeview_writing& w, const fact_type& one );

	uint32_t codeview_method ( codeview_writing& w, int32_t callable, int32_t holder, int32_t implied, bool constructs );

	uint32_t codeview_record ( codeview_writing& w, const fact_type& one, bool forward );

	uint32_t codeview_choice ( codeview_writing& w, const fact_type& one );

	void codeview_member ( codeview_writing& w, const fact_type& holder, const fact_member& one, stock::list < uint8_t >& out );

	void codeview_methods ( codeview_writing& w, int32_t holder, stock::list < stock::list < uint8_t > >& out );

	uint16_t codeview_method_marks ( const fact_method& one );

	uint32_t codeview_list ( codeview_writing& w, const stock::list < stock::list < uint8_t > >& parts );

	uint32_t codeview_text_id ( codeview_writing& w, const stock::text& letters );

	uint32_t codeview_function_id ( codeview_writing& w, const fact_function& one );

	int32_t codeview_section ( codeview_writing& w, int32_t beside );

	int32_t codeview_open ( stock::list < uint8_t >& out, uint32_t kind );

	void codeview_close ( stock::list < uint8_t >& out, int32_t start );

	void codeview_address ( coff_section& into, uint16_t machine, int32_t symbol, uint32_t offset );

	void codeview_function ( codeview_writing& w, const fact_function& one );

	void codeview_variable ( codeview_writing& w, const fact_variable& one, stock::list < uint8_t >& out );

	void codeview_blocks ( codeview_writing& w, const fact_function& from, int32_t& at, int32_t end, coff_section& out );

	void codeview_lines ( codeview_writing& w, const fact_function& one, coff_section& out );

	void codeview_global ( codeview_writing& w, const fact_global& one, coff_section& out );

	void codeview_unit ( codeview_writing& w, int32_t section );

	void codeview_files ( codeview_writing& w, stock::list < uint8_t >& names, stock::list < uint8_t >& files );

}