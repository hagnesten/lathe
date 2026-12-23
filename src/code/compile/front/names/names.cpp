#include "code/compile/front/names/names.h"
#include "stock/strings/writer/writer.h"
#include "code/compile/front/supplied/supplied.h"
#include "code/compile/front/traits/traits.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/text/text.h"

constinit const char* const code::names_keywords [ KEYWORD_COUNT ] = {

	"alignas", "alignof", "asm", "auto", "bool", "break", "case", "catch", "char", "char8_t", "char16_t", "char32_t", "class", "concept", "const", "consteval", "constexpr", "constinit", "const_cast", "continue", "co_await", "co_return", "co_yield", "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false", "float", "for", "friend", "goto", "if", "inline", "int", "long", "mutable", "namespace", "new", "noexcept", "nullptr", "operator", "private", "protected", "public", "register", "reinterpret_cast", "requires", "return", "short", "signed", "sizeof", "static", "static_assert", "static_cast", "struct", "switch", "template", "this", "thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned", "using", "virtual", "void", "volatile", "wchar_t", "while",
	"__declspec", "__attribute__", "__int64", "__int128", "__forceinline", "__cdecl", "__stdcall", "__vectorcall", "__restrict", "_Atomic", "_Complex", "_BitInt", "__real__", "__imag__", "__ptr32", "__uptr", "__uuidof", "__if_exists", "__if_not_exists", "__try", "__except", "__finally", "__leave", "__underlying_type", "__make_integer_seq", "__type_pack_element", "__remove_const", "__remove_volatile", "__remove_cv", "__remove_reference_t", "__remove_cvref", "__remove_pointer", "__remove_extent", "__remove_all_extents", "__add_pointer", "__add_lvalue_reference", "__add_rvalue_reference", "__decay", "__typeof__", "__func__", "__FUNCTION__", "__PRETTY_FUNCTION__", "__FUNCSIG__", "final", "override",
	"defined", "__VA_ARGS__", "__VA_OPT__", "__has_include", "__has_include_next", "__has_attribute", "__has_cpp_attribute", "__has_c_attribute", "__has_embed", "__has_builtin", "__has_feature", "_Pragma"

};

constinit const code::operator_word code::names_operators [ NAMES_OPERATORS ] = {
	{ "and", "&&" }, { "and_eq", "&=" }, { "bitand", "&" }, { "bitor", "|" }, { "compl", "~" }, { "not", "!" }, { "not_eq", "!=" }, { "or", "||" }, { "or_eq", "|=" }, { "xor", "^" }, { "xor_eq", "^=" }
};

constinit const code::name_spelling code::names_spellings [ NAMES_SPELLINGS ] = {

	{ "__inline", KEYWORD_INLINE }, { "__inline__", KEYWORD_INLINE }, { "__volatile", KEYWORD_VOLATILE }, { "__volatile__", KEYWORD_VOLATILE },
	{ "__const", KEYWORD_CONST }, { "__const__", KEYWORD_CONST }, { "__signed", KEYWORD_SIGNED }, { "__signed__", KEYWORD_SIGNED },
	{ "__alignof", KEYWORD_ALIGNOF }, { "__alignof__", KEYWORD_ALIGNOF }, { "_Alignof", KEYWORD_ALIGNOF }, { "_Alignas", KEYWORD_ALIGNAS },
	{ "__asm", KEYWORD_ASM }, { "__asm__", KEYWORD_ASM }, { "__thread", KEYWORD_THREAD_LOCAL }, { "_Thread_local", KEYWORD_THREAD_LOCAL },
	{ "_Static_assert", KEYWORD_STATIC_ASSERT }, { "_Bool", KEYWORD_BOOL }, { "__nullptr", KEYWORD_NULLPTR }, { "__restrict__", KEYWORD_RESTRICT },
	{ "__attribute", KEYWORD_ATTRIBUTE }, { "__int8", KEYWORD_CHAR }, { "__int16", KEYWORD_SHORT }, { "__int32", KEYWORD_INT },
	{ "__decltype", KEYWORD_DECLTYPE }, { "_int64", KEYWORD_INT64 }, { "_inline", KEYWORD_INLINE }, { "_forceinline", KEYWORD_FORCEINLINE },
	{ "_declspec", KEYWORD_DECLSPEC }, { "_cdecl", KEYWORD_CDECL }, { "_stdcall", KEYWORD_STDCALL }, { "_vectorcall", KEYWORD_VECTORCALL }, { "__fastcall", KEYWORD_CDECL },
	{ "__thiscall", KEYWORD_CDECL }, { "__clrcall", KEYWORD_CDECL }, { "__unaligned", KEYWORD_CDECL }, { "_unaligned", KEYWORD_CDECL },
	{ "__ptr64", KEYWORD_CDECL }, { "__w64", KEYWORD_CDECL }, { "_restrict", KEYWORD_RESTRICT },
	{ "__sptr", KEYWORD_CDECL }, { "_ptr32", KEYWORD_SHORT_POINTER }, { "_ptr64", KEYWORD_CDECL }, { "_uptr", KEYWORD_UNSIGNED_POINTER },
	{ "__complex__", KEYWORD_COMPLEX }, { "__complex", KEYWORD_COMPLEX }, { "__real", KEYWORD_REAL_PART }, { "__imag", KEYWORD_IMAGINARY_PART },
	{ "_uuidof", KEYWORD_UUIDOF }, { "__typeof", KEYWORD_TYPEOF }, { "__wchar_t", KEYWORD_WCHAR_T }, { "__interface", KEYWORD_STRUCT },
	{ "_try", KEYWORD_GUARDED }, { "_except", KEYWORD_EXCEPT }, { "_finally", KEYWORD_FINALLY }, { "_leave", KEYWORD_LEAVE },
	{ "restrict", KEYWORD_RESTRICT, 1999 }, { "typeof", KEYWORD_TYPEOF, 1999 }, { "typeof_unqual", KEYWORD_TYPEOF, 2023 }, { "__auto_type", KEYWORD_AUTO, 1999 }, { "_Noreturn", KEYWORD_CDECL, 1999 }

};

constinit const code::keyword code::names_only_cpp [ NAMES_ONLY_CPP ] = {

	KEYWORD_CATCH, KEYWORD_CHAR8_T, KEYWORD_CHAR16_T, KEYWORD_CHAR32_T, KEYWORD_CLASS, KEYWORD_CONCEPT, KEYWORD_CONSTEVAL, KEYWORD_CONSTINIT, KEYWORD_CONST_CAST, KEYWORD_CO_AWAIT, KEYWORD_CO_RETURN, KEYWORD_CO_YIELD,
	KEYWORD_DECLTYPE, KEYWORD_DELETE, KEYWORD_DYNAMIC_CAST, KEYWORD_EXPLICIT, KEYWORD_EXPORT, KEYWORD_FRIEND, KEYWORD_MUTABLE, KEYWORD_NAMESPACE, KEYWORD_NEW, KEYWORD_NOEXCEPT, KEYWORD_OPERATOR,
	KEYWORD_PRIVATE, KEYWORD_PROTECTED, KEYWORD_PUBLIC, KEYWORD_REINTERPRET_CAST, KEYWORD_REQUIRES, KEYWORD_STATIC_CAST, KEYWORD_TEMPLATE, KEYWORD_THIS, KEYWORD_THROW, KEYWORD_TRY, KEYWORD_TYPEID, KEYWORD_TYPENAME,
	KEYWORD_USING, KEYWORD_VIRTUAL, KEYWORD_WCHAR_T, KEYWORD_UUIDOF, KEYWORD_UNDERLYING_TYPE, KEYWORD_MAKE_SEQUENCE, KEYWORD_PACK_ELEMENT, KEYWORD_ADD_LVALUE_REFERENCE, KEYWORD_ADD_RVALUE_REFERENCE,
	KEYWORD_REMOVE_REFERENCE, KEYWORD_FINAL, KEYWORD_OVERRIDE

};

constinit const code::keyword code::names_since_c_23 [ NAMES_SINCE_C_23 ] = {

	KEYWORD_ALIGNAS, KEYWORD_ALIGNOF, KEYWORD_BOOL, KEYWORD_CONSTEXPR, KEYWORD_FALSE, KEYWORD_NULLPTR, KEYWORD_STATIC_ASSERT, KEYWORD_THREAD_LOCAL, KEYWORD_TRUE

};

bool code::names_reserved_in_c ( int32_t meaning, int32_t year, os::system_kind system ) {

	for ( keyword one : names_only_cpp )
		if ( one == meaning )
			return false;

	for ( keyword one : names_since_c_23 )
		if ( one == meaning )
			return year >= 2023 || ( one == KEYWORD_STATIC_ASSERT && system == os::system_kind::WINDOWS );

	return true;

}

int32_t code::names_plain ( name_table& table, int32_t name ) {

	name_entry made = table.entries [ name ];

	table.entries.push ( made );

	return table.entries.count ( ) - 1;

}

void code::names_start_keyword ( name_table& table, const char* letters, int32_t meaning, os::system_kind system ) {

	stock::writer kept;
	bool windows_only = meaning >= KEYWORD_UUIDOF && meaning <= KEYWORD_LEAVE;

	kept.add ( windows_only && system != os::system_kind::WINDOWS ? " " : "" ).add ( letters );
	names_intern ( table, kept.get ( ), kept.size ( ) );

}

void code::names_start ( name_table& table, os::system_kind system ) {

	table.slots.clear ( );
	table.entries.clear ( );
	stock::arena_reset ( table.letters );
	table.letters.tag = stock::memory_tag::CODE;
	table.slots.fill ( NAMES_FIRST_SLOTS, -1 );
	table.entries.reserve ( NAMES_FIRST_SLOTS / 2 );

	for ( int32_t i = 0; i < KEYWORD_COUNT; i++ )
		names_start_keyword ( table, names_keywords [ i ], i, system );

	for ( const supplied_function& one : supplied_functions )
		names_intern ( table, one.name );

	for ( const trait& one : traits_known )
		names_intern ( table, one.name );

	for ( const name_spelling& one : names_spellings )
		names_start_keyword ( table, one.letters, one.meaning, system );

	for ( const operator_word& one : names_operators )
		names_intern ( table, one.word );

}

bool code::names_supplied ( int32_t name ) {

	return ( name >= KEYWORD_UNDERLYING_TYPE && name <= KEYWORD_TYPEOF ) || ( name >= KEYWORD_COUNT && name < KEYWORD_COUNT + SUPPLIED_COUNT + TRAITS_COUNT );

}

const char* code::names_operator ( int32_t name ) {

	int32_t first = KEYWORD_COUNT + SUPPLIED_COUNT + TRAITS_COUNT + NAMES_SPELLINGS;

	return name >= first && name < first + NAMES_OPERATORS ? names_operators [ name - first ].mark : nullptr;

}

int32_t code::names_meaning ( int32_t name, int32_t c_year ) {

	int32_t first = KEYWORD_COUNT + SUPPLIED_COUNT + TRAITS_COUNT;

	if ( name < first || name >= first + NAMES_SPELLINGS || names_spellings [ name - first ].only_c_since > c_year )
		return name;

	return names_spellings [ name - first ].meaning;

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