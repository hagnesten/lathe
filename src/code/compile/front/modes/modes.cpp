#include "code/compile/front/modes/modes.h"
#include "code/compile/front/complex_values/complex_values.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/front/types/types.h"

const code::mode_name code::modes_known [ MODES_COUNT ] = {
	{ "QI", 1, false }, { "byte", 1, false }, { "HI", 2, false }, { "SI", 4, false }, { "DI", 8, false }, { "word", 8, false },
	{ "pointer", 8, false }, { "unwind_word", 8, false }, { "libgcc_cmp_return", 8, false }, { "TI", 16, false }, { "SF", 4, true }, { "DF", 8, true }, { "XF", 16, true }, { "TF", 16, true },
	{ "SC", 4, true }, { "DC", 8, true }, { "XC", 16, true }, { "TC", 16, true }
};

int32_t code::modes_of ( translation& t, int32_t type, int32_t mode, int32_t place ) {

	if ( mode < 0 || types_is_dependent ( t.types, type ) )
		return type;

	stock::text asked ( names_letters ( t.names, mode ) );
	int32_t plain = types_unqualified ( t.types, type );
	int32_t part = complex_part ( t, plain );

	plain = part != 0 ? part : plain;

	if ( types_kind ( t.types, plain ) == type_kind::ENUM )
		plain = t.enums [ types_at ( t.types, plain ).entity ].underlying;

	bool integer = types_is_integer ( t.types, plain ) && types_kind ( t.types, plain ) != type_kind::BOOL;
	bool is_signed = integer && types_is_signed ( t.types, plain );
	bool long_is_wide = t.types.long_size == 8;

	if ( asked.size ( ) > 4 && asked.starts ( "__" ) && asked.ends ( "__" ) )
		asked = asked.part ( 2, asked.size ( ) - 4 );

	for ( const mode_name& known : modes_known ) {

		if ( !( asked == known.name ) || ( known.real ? !types_is_floating ( t.types, plain ) || asked.ends ( "C" ) != ( part != 0 ) : !integer ) )
			continue;

		bool wider = asked [ 0 ] == 'X' || t.module.processor == os::processor_kind::ARM64;
		type_kind kind = known.bytes == 4 ? type_kind::FLOAT : known.bytes == 8 ? type_kind::DOUBLE : wider ? type_kind::LDOUBLE : type_kind::FLOAT128;

		if ( !known.real ) {

			switch ( known.bytes ) {

				case 1: kind = is_signed ? type_kind::SCHAR : type_kind::UCHAR; break;
				case 2: kind = is_signed ? type_kind::SHORT : type_kind::USHORT; break;
				case 4: kind = is_signed ? type_kind::INT : type_kind::UINT; break;
				case 8: kind = long_is_wide ? is_signed ? type_kind::LONG : type_kind::ULONG : is_signed ? type_kind::LLONG : type_kind::ULLONG; break;
				default: kind = is_signed ? type_kind::INT128 : type_kind::UINT128; break;

			}

		}

		int32_t made = part != 0 ? complex_type ( t, types_builtin ( kind ), place ) : types_builtin ( kind );

		return types_qualified ( t.types, made, types_qualifiers ( t.types, type ) );

	}

	stock::writer message;

	message.add ( "the mode " ).add ( asked ).add ( " does not go with this type" );
	read_problem ( t, place, message );

	return type;

}