#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/memory/arena/arena.h"
#include "os/process/machine/machine.h"

#define NAMES_FIRST_SLOTS 1024
#define NAMES_MOST 16777216
#define NAMES_SPELLINGS 61
#define NAMES_OPERATORS 11
#define NAMES_ONLY_CPP 47
#define NAMES_SINCE_C_23 9

namespace code {

	enum keyword : int32_t {

		KEYWORD_ALIGNAS,
		KEYWORD_ALIGNOF,
		KEYWORD_ASM,
		KEYWORD_AUTO,
		KEYWORD_BOOL,
		KEYWORD_BREAK,
		KEYWORD_CASE,
		KEYWORD_CATCH,
		KEYWORD_CHAR,
		KEYWORD_CHAR8_T,
		KEYWORD_CHAR16_T,
		KEYWORD_CHAR32_T,
		KEYWORD_CLASS,
		KEYWORD_CONCEPT,
		KEYWORD_CONST,
		KEYWORD_CONSTEVAL,
		KEYWORD_CONSTEXPR,
		KEYWORD_CONSTINIT,
		KEYWORD_CONST_CAST,
		KEYWORD_CONTINUE,
		KEYWORD_CO_AWAIT,
		KEYWORD_CO_RETURN,
		KEYWORD_CO_YIELD,
		KEYWORD_DECLTYPE,
		KEYWORD_DEFAULT,
		KEYWORD_DELETE,
		KEYWORD_DO,
		KEYWORD_DOUBLE,
		KEYWORD_DYNAMIC_CAST,
		KEYWORD_ELSE,
		KEYWORD_ENUM,
		KEYWORD_EXPLICIT,
		KEYWORD_EXPORT,
		KEYWORD_EXTERN,
		KEYWORD_FALSE,
		KEYWORD_FLOAT,
		KEYWORD_FOR,
		KEYWORD_FRIEND,
		KEYWORD_GOTO,
		KEYWORD_IF,
		KEYWORD_INLINE,
		KEYWORD_INT,
		KEYWORD_LONG,
		KEYWORD_MUTABLE,
		KEYWORD_NAMESPACE,
		KEYWORD_NEW,
		KEYWORD_NOEXCEPT,
		KEYWORD_NULLPTR,
		KEYWORD_OPERATOR,
		KEYWORD_PRIVATE,
		KEYWORD_PROTECTED,
		KEYWORD_PUBLIC,
		KEYWORD_REGISTER,
		KEYWORD_REINTERPRET_CAST,
		KEYWORD_REQUIRES,
		KEYWORD_RETURN,
		KEYWORD_SHORT,
		KEYWORD_SIGNED,
		KEYWORD_SIZEOF,
		KEYWORD_STATIC,
		KEYWORD_STATIC_ASSERT,
		KEYWORD_STATIC_CAST,
		KEYWORD_STRUCT,
		KEYWORD_SWITCH,
		KEYWORD_TEMPLATE,
		KEYWORD_THIS,
		KEYWORD_THREAD_LOCAL,
		KEYWORD_THROW,
		KEYWORD_TRUE,
		KEYWORD_TRY,
		KEYWORD_TYPEDEF,
		KEYWORD_TYPEID,
		KEYWORD_TYPENAME,
		KEYWORD_UNION,
		KEYWORD_UNSIGNED,
		KEYWORD_USING,
		KEYWORD_VIRTUAL,
		KEYWORD_VOID,
		KEYWORD_VOLATILE,
		KEYWORD_WCHAR_T,
		KEYWORD_WHILE,
		KEYWORD_DECLSPEC,
		KEYWORD_ATTRIBUTE,
		KEYWORD_INT64,
		KEYWORD_INT128,
		KEYWORD_FORCEINLINE,
		KEYWORD_CDECL,
		KEYWORD_STDCALL,
		KEYWORD_VECTORCALL,
		KEYWORD_RESTRICT,
		KEYWORD_ATOMIC,
		KEYWORD_COMPLEX,
		KEYWORD_BIT_INT,
		KEYWORD_REAL_PART,
		KEYWORD_IMAGINARY_PART,
		KEYWORD_SHORT_POINTER,
		KEYWORD_UNSIGNED_POINTER,
		KEYWORD_UUIDOF,
		KEYWORD_IF_EXISTS,
		KEYWORD_IF_NOT_EXISTS,
		KEYWORD_GUARDED,
		KEYWORD_EXCEPT,
		KEYWORD_FINALLY,
		KEYWORD_LEAVE,
		KEYWORD_UNDERLYING_TYPE,
		KEYWORD_MAKE_SEQUENCE,
		KEYWORD_PACK_ELEMENT,
		KEYWORD_REMOVE_CONST,
		KEYWORD_REMOVE_VOLATILE,
		KEYWORD_REMOVE_CV,
		KEYWORD_REMOVE_REFERENCE,
		KEYWORD_REMOVE_CVREF,
		KEYWORD_REMOVE_POINTER,
		KEYWORD_REMOVE_EXTENT,
		KEYWORD_REMOVE_ALL_EXTENTS,
		KEYWORD_ADD_POINTER,
		KEYWORD_ADD_LVALUE_REFERENCE,
		KEYWORD_ADD_RVALUE_REFERENCE,
		KEYWORD_DECAY,
		KEYWORD_TYPEOF,
		KEYWORD_FUNCTION_PLAIN,
		KEYWORD_FUNCTION_QUALIFIED,
		KEYWORD_FUNCTION_WHOLE,
		KEYWORD_FUNCTION_SIGNATURE,
		KEYWORD_FINAL,
		KEYWORD_OVERRIDE,
		KEYWORD_DEFINED,
		KEYWORD_VA_ARGS,
		KEYWORD_VA_OPT,
		KEYWORD_HAS_INCLUDE,
		KEYWORD_HAS_INCLUDE_NEXT,
		KEYWORD_HAS_ATTRIBUTE,
		KEYWORD_HAS_CPP_ATTRIBUTE,
		KEYWORD_HAS_C_ATTRIBUTE,
		KEYWORD_HAS_EMBED,
		KEYWORD_HAS_BUILTIN,
		KEYWORD_HAS_FEATURE,
		KEYWORD_PRAGMA_OPERATOR,
		KEYWORD_COUNT

	};

	struct name_entry {

		const char* letters = "";
		int32_t size = 0;
		uint32_t hash = 0;

	};

	struct name_table {

		stock::list < int32_t > slots;
		stock::list < name_entry > entries;
		stock::arena letters;

	};

	struct operator_word {

		const char* word;
		const char* mark;

	};

	struct name_spelling {

		const char* letters = "";
		keyword meaning = KEYWORD_COUNT;
		int32_t only_c_since = 0;

	};

	extern const char* const names_keywords [ KEYWORD_COUNT ];

	extern const name_spelling names_spellings [ NAMES_SPELLINGS ];

	extern const operator_word names_operators [ NAMES_OPERATORS ];

	extern const keyword names_only_cpp [ NAMES_ONLY_CPP ];

	extern const keyword names_since_c_23 [ NAMES_SINCE_C_23 ];

	void names_start ( name_table& table, os::system_kind system );

	void names_start_keyword ( name_table& table, const char* letters, int32_t meaning, os::system_kind system );

	bool names_reserved_in_c ( int32_t meaning, int32_t year, os::system_kind system );

	int32_t names_plain ( name_table& table, int32_t name );

	bool names_supplied ( int32_t name );

	int32_t names_meaning ( int32_t name, int32_t c_year );

	const char* names_operator ( int32_t name );

	uint32_t names_hash ( const char* letters, int32_t size );

	int32_t names_intern ( name_table& table, const char* letters, int32_t size );

	int32_t names_intern ( name_table& table, const char* letters );

	int32_t names_find ( const name_table& table, const char* letters, int32_t size );

	void names_grow ( name_table& table );

	const char* names_letters ( const name_table& table, int32_t name );

	int32_t names_size ( const name_table& table, int32_t name );

	bool names_is ( const name_table& table, int32_t name, const char* letters );

}