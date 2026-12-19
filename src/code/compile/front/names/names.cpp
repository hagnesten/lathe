#include "code/compile/front/names/names.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/text/text.h"

constinit const char* const code::names_keywords [ KEYWORD_COUNT ] = {

	"alignas", "alignof", "asm", "auto", "bool", "break", "case", "catch", "char", "char8_t", "char16_t", "char32_t", "class", "concept", "const", "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await", "co_return", "co_yield", "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false", "float", "for", "friend", "goto", "if", "inline", "int", "long", "mutable", "namespace", "new", "noexcept", "nullptr", "operator", "private", "protected", "public", "register", "reinterpret_cast", "requires", "return", "short", "signed", "sizeof", "static", "static_assert", "static_cast", "struct", "switch", "template", "this", "thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using", "virtual", "void", "volatile", "wchar_t", "while",
	"__declspec", "__attribute__", "__builtin_offsetof", "__builtin_sqrtf", "__builtin_sqrt", "__int64", "__forceinline", "__cdecl", "__stdcall", "__restrict", "__is_trivially_copyable", "__is_trivially_destructible", "__builtin_mul_overflow", "__builtin_add_overflow", "__builtin_sub_overflow", "__builtin_expect", "__builtin_unreachable", "__builtin_trap", "__builtin_bit_cast", "__fastfail", "final", "override",
	"defined", "__VA_ARGS__", "__VA_OPT__", "__has_include", "__has_include_next", "__has_attribute", "__has_cpp_attribute", "__has_builtin", "__has_feature", "_Pragma"

};

void code::names_start ( name_table& table ) {

	table.slots.clear ( );
	table.entries.clear ( );
	stock::arena_reset ( table.letters );
	table.letters.tag = stock::memory_tag::CODE;
	table.slots.fill ( NAMES_FIRST_SLOTS, -1 );
	table.entries.reserve ( NAMES_FIRST_SLOTS / 2 );

	for ( int32_t i = 0; i < KEYWORD_COUNT; i++ )
		names_intern ( table, names_keywords [ i ] );

}

uint32_t code::names_hash ( const char* letters, int32_t size ) {

	uint32_t hash = 2166136261u;

	for ( int32_t i = 0; i < size; i++ )
		hash = ( hash ^ static_cast < uint8_t > ( letters [ i ] ) ) * 16777619u;

	return hash;

}

int32_t code::names_intern ( name_table& table, const char* letters, int32_t size ) {

	if ( table.slots.empty ( ) )
		table.slots.fill ( NAMES_FIRST_SLOTS, -1 );

	uint32_t hash = names_hash ( letters, size );
	int32_t mask = table.slots.count ( ) - 1;

	for ( int32_t at = static_cast < int32_t > ( hash & static_cast < uint32_t > ( mask ) ); ; at = ( at + 1 ) & mask ) {

		int32_t entry = table.slots [ at ];

		if ( entry < 0 ) {

			if ( table.entries.count ( ) >= NAMES_MOST )
				return -1;

			char* kept = static_cast < char* > ( stock::arena_take ( table.letters, size + 1, 1 ) );

			stock::bytes_copy ( kept, letters, size );
			kept [ size ] = 0;

			name_entry made;

			made.letters = kept;
			made.size = size;
			made.hash = hash;
			table.slots [ at ] = table.entries.count ( );
			table.entries.push ( made );

			if ( table.entries.count ( ) * 2 > table.slots.count ( ) )
				names_grow ( table );

			return table.entries.count ( ) - 1;

		}

		const name_entry& one = table.entries [ entry ];

		if ( one.hash == hash && one.size == size && stock::bytes_equal ( one.letters, letters, size ) )
			return entry;

	}

}

int32_t code::names_intern ( name_table& table, const char* letters ) {

	return names_intern ( table, letters, stock::length ( letters ) );

}

int32_t code::names_find ( const name_table& table, const char* letters, int32_t size ) {

	if ( table.slots.empty ( ) )
		return -1;

	uint32_t hash = names_hash ( letters, size );
	int32_t mask = table.slots.count ( ) - 1;

	for ( int32_t at = static_cast < int32_t > ( hash & static_cast < uint32_t > ( mask ) ); ; at = ( at + 1 ) & mask ) {

		int32_t entry = table.slots [ at ];

		if ( entry < 0 )
			return -1;

		const name_entry& one = table.entries [ entry ];

		if ( one.hash == hash && one.size == size && stock::bytes_equal ( one.letters, letters, size ) )
			return entry;

	}

}

void code::names_grow ( name_table& table ) {

	int32_t size = table.slots.count ( ) * 2;
	int32_t mask = size - 1;

	table.slots.fill ( size, -1 );

	for ( int32_t i = 0; i < table.entries.count ( ); i++ ) {

		int32_t at = static_cast < int32_t > ( table.entries [ i ].hash & static_cast < uint32_t > ( mask ) );

		while ( table.slots [ at ] >= 0 )
			at = ( at + 1 ) & mask;

		table.slots [ at ] = i;

	}

}

const char* code::names_letters ( const name_table& table, int32_t name ) {

	return name >= 0 && name < table.entries.count ( ) ? table.entries [ name ].letters : "";

}

int32_t code::names_size ( const name_table& table, int32_t name ) {

	return name >= 0 && name < table.entries.count ( ) ? table.entries [ name ].size : 0;

}

bool code::names_is ( const name_table& table, int32_t name, const char* letters ) {

	return name >= 0 && name < table.entries.count ( ) && stock::equal ( table.entries [ name ].letters, letters );

}