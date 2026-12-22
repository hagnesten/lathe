#include "shade/calls/calls.h"
#include "shade/expressions/expressions.h"

const char* shade::intrinsic_name ( intrinsic of ) {

	const char* names [ static_cast < int32_t > ( intrinsic::COUNT ) ] = { "", "abs", "sign", "floor", "ceil", "round", "trunc", "fract", "min", "max", "clamp", "saturate", "lerp", "step", "smoothstep", "sqrt", "rsqrt", "pow", "exp", "exp2", "log", "log2", "sin", "cos", "tan", "asin", "acos", "atan", "atan2", "sinh", "cosh", "tanh", "mod", "fmod", "dot", "cross", "length", "distance", "normalize", "reflect", "refract", "any", "all", "select", "transpose", "determinant", "inverse", "ddx", "ddy", "fwidth", "sample", "sample_level", "sample_bias", "sample_grad", "sample_compare", "load", "store", "size", "levels", "gather", "count_bits", "first_bit_low", "first_bit_high", "reverse_bits", "as_float", "as_int", "as_uint", "is_nan", "is_inf", "count" };

	return names [ static_cast < int32_t > ( of ) ];

}

shade::intrinsic shade::intrinsic_named ( slice name ) {

	for ( int32_t i = 1; i < static_cast < int32_t > ( intrinsic::COUNT ); i++ )
		if ( slice_is ( name, intrinsic_name ( static_cast < intrinsic > ( i ) ) ) )
			return static_cast < intrinsic > ( i );

	return intrinsic::NONE;

}

shade::call_shape shade::intrinsic_shape ( intrinsic of ) {

	switch ( of ) {

		case intrinsic::ABS:
		case intrinsic::SIGN:
		case intrinsic::MIN:
		case intrinsic::MAX:
		case intrinsic::CLAMP:
			return call_shape::NUMBER;

		case intrinsic::COUNT_BITS:
		case intrinsic::FIRST_BIT_LOW:
		case intrinsic::FIRST_BIT_HIGH:
		case intrinsic::REVERSE_BITS:
			return call_shape::WHOLE;

		case intrinsic::DOT:
		case intrinsic::CROSS:
		case intrinsic::LENGTH:
		case intrinsic::DISTANCE:
		case intrinsic::NORMALIZE:
		case intrinsic::REFLECT:
		case intrinsic::REFRACT:
		case intrinsic::ANY:
		case intrinsic::ALL:
		case intrinsic::SELECT:
			return call_shape::VECTOR;

		case intrinsic::TRANSPOSE:
		case intrinsic::DETERMINANT:
		case intrinsic::INVERSE:
			return call_shape::MATRIX;

		case intrinsic::SAMPLE:
		case intrinsic::SAMPLE_LEVEL:
		case intrinsic::SAMPLE_BIAS:
		case intrinsic::SAMPLE_GRAD:
		case intrinsic::SAMPLE_COMPARE:
		case intrinsic::LOAD:
		case intrinsic::STORE:
		case intrinsic::SIZE:
		case intrinsic::LEVELS:
		case intrinsic::GATHER:
		case intrinsic::BUFFER_COUNT:
			return call_shape::TEXTURE;

		case intrinsic::AS_FLOAT:
		case intrinsic::AS_INT:
		case intrinsic::AS_UINT:
		case intrinsic::IS_NAN:
		case intrinsic::IS_INF:
			return call_shape::OTHER;

		default:
			return call_shape::REAL;

	}

}

int32_t shade::intrinsic_arguments ( intrinsic of ) {

	switch ( of ) {

		case intrinsic::MIN:
		case intrinsic::MAX:
		case intrinsic::POW:
		case intrinsic::ATAN2:
		case intrinsic::MOD:
		case intrinsic::FMOD:
		case intrinsic::STEP:
		case intrinsic::DOT:
		case intrinsic::CROSS:
		case intrinsic::DISTANCE:
		case intrinsic::REFLECT:
			return 2;

		case intrinsic::CLAMP:
		case intrinsic::LERP:
		case intrinsic::SMOOTHSTEP:
		case intrinsic::REFRACT:
		case intrinsic::SELECT:
			return 3;

		default:
			return 1;

	}

}

bool shade::intrinsic_pixel_only ( intrinsic of ) {

	return of == intrinsic::DDX || of == intrinsic::DDY || of == intrinsic::FWIDTH || of == intrinsic::SAMPLE || of == intrinsic::SAMPLE_BIAS || of == intrinsic::SAMPLE_COMPARE;

}

bool shade::intrinsic_real ( checker& state, node*& argument ) {

	const type* of = argument->of;

	if ( !type_is_number ( of ) || of->kind == type_kind::MATRIX ) {

		fail ( *state.report, argument->where, "expected a float or float vector, not %", of );

		return false;

	}

	if ( of->of != scalar::FLOAT )
		return convert_to ( state, argument, type_number ( state.types, scalar::FLOAT, of->rows ), true );

	return true;

}

int32_t shade::texture_coordinates ( const type* texture, bool with_layer ) {

	switch ( texture->shape ) {

		case texture_shape::TWO_D:
		case texture_shape::TWO_D_SAMPLES: return 2;
		case texture_shape::TWO_D_ARRAY: return with_layer ? 3 : 2;
		case texture_shape::THREE_D: return 3;
		case texture_shape::CUBE: return 3;
		case texture_shape::CUBE_ARRAY: return with_layer ? 4 : 3;
		default: return 0;

	}

}

const shade::type* shade::intrinsic_check ( checker& state, node*& slot, intrinsic which ) {

	node* made = slot;
	int32_t count = 0;
	bool broken = false;

	for ( node** at = &made->first; *at; at = &( *at )->next ) {

		broken = check_expression ( state, *at )->kind == type_kind::BROKEN || broken;
		count++;

	}

	made->kind = node_kind::INTRINSIC;
	made->intrinsic = static_cast < int32_t > ( which );

	if ( broken )
		return made->of = state.types.broken;

	if ( intrinsic_pixel_only ( which ) && state.current )
		state.current->pixel_only = true;

	auto wants = [ & ] ( int32_t number ) {

		if ( count == number )
			return true;

		fail ( *state.report, made->where, "% takes % arguments, not %", intrinsic_name ( which ), number, count );

		return false;

	};

	auto arg = [ & ] ( int32_t i ) -> node*& {

		node** at = &made->first;

		for ( int32_t k = 0; k < i; k++ )
			at = &( *at )->next;

		return *at;

	};
	const type* broken_type = state.types.broken;
	const type* real = type_number ( state.types, scalar::FLOAT, 1 );

	switch ( which ) {

		case intrinsic::FLOOR:
		case intrinsic::CEIL:
		case intrinsic::ROUND:
		case intrinsic::TRUNC:
		case intrinsic::FRACT:
		case intrinsic::SQRT:
		case intrinsic::RSQRT:
		case intrinsic::EXP:
		case intrinsic::EXP2:
		case intrinsic::LOG:
		case intrinsic::LOG2:
		case intrinsic::SIN:
		case intrinsic::COS:
		case intrinsic::TAN:
		case intrinsic::ASIN:
		case intrinsic::ACOS:
		case intrinsic::ATAN:
		case intrinsic::SINH:
		case intrinsic::COSH:
		case intrinsic::TANH:
		case intrinsic::SATURATE:
		case intrinsic::DDX:
		case intrinsic::DDY:
		case intrinsic::FWIDTH:

			if ( !wants ( 1 ) || !intrinsic_real ( state, arg ( 0 ) ) )
				return made->of = broken_type;

			return made->of = arg ( 0 )->of;

		case intrinsic::ABS:
		case intrinsic::SIGN:

			if ( !wants ( 1 ) )
				return made->of = broken_type;

			if ( !type_is_number ( arg ( 0 )->of ) || arg ( 0 )->of->kind == type_kind::MATRIX || arg ( 0 )->of->of == scalar::UINT ) {

				fail ( *state.report, made->where, "% takes a float or int, not %", intrinsic_name ( which ), arg ( 0 )->of );

				return made->of = broken_type;

			}

			return made->of = arg ( 0 )->of;

		case intrinsic::MIN:
		case intrinsic::MAX:

			if ( !wants ( 2 ) )
				return made->of = broken_type;

			return made->of = unify_numbers ( state, arg ( 0 ), arg ( 1 ), made->where, intrinsic_name ( which ) );

		case intrinsic::POW:
		case intrinsic::ATAN2:
		case intrinsic::MOD:
		case intrinsic::FMOD:
		case intrinsic::STEP: {

			if ( !wants ( 2 ) || !intrinsic_real ( state, arg ( 0 ) ) || !intrinsic_real ( state, arg ( 1 ) ) )
				return made->of = broken_type;

			return made->of = unify_numbers ( state, arg ( 0 ), arg ( 1 ), made->where, intrinsic_name ( which ) );

		}

		case intrinsic::CLAMP: {

			if ( !wants ( 3 ) )
				return made->of = broken_type;

			const type* of = unify_numbers ( state, arg ( 0 ), arg ( 1 ), made->where, "clamp" );

			if ( of->kind == type_kind::BROKEN )
				return made->of = of;

			of = unify_numbers ( state, arg ( 0 ), arg ( 2 ), made->where, "clamp" );

			if ( of->kind != type_kind::BROKEN && !types_same ( arg ( 1 )->of, of ) )
				convert_to ( state, arg ( 1 ), of, true );

			return made->of = of;

		}

		case intrinsic::LERP:
		case intrinsic::SMOOTHSTEP: {

			if ( !wants ( 3 ) || !intrinsic_real ( state, arg ( 0 ) ) || !intrinsic_real ( state, arg ( 1 ) ) || !intrinsic_real ( state, arg ( 2 ) ) )
				return made->of = broken_type;

			int32_t shape = which == intrinsic::LERP ? 0 : 2;
			const type* of = arg ( shape )->of;

			for ( int32_t i = 0; i < 3; i++ ) {

				if ( arg ( i )->of->rows == of->rows )
					continue;

				if ( arg ( i )->of->rows == 1 && of->rows > 1 ) {

					arg ( i ) = convert_node ( state, arg ( i ), of );

				} else if ( of->rows == 1 && arg ( i )->of->rows > 1 ) {

					of = arg ( i )->of;
					i = -1;

				} else {

					fail ( *state.report, made->where, "% needs matching sizes", intrinsic_name ( which ) );

					return made->of = broken_type;

				}

			}

			return made->of = of;

		}

		case intrinsic::DOT:
		case intrinsic::DISTANCE:

			if ( !wants ( 2 ) || !intrinsic_real ( state, arg ( 0 ) ) || !intrinsic_real ( state, arg ( 1 ) ) )
				return made->of = broken_type;

			if ( !types_same ( arg ( 0 )->of, arg ( 1 )->of ) ) {

				fail ( *state.report, made->where, "% needs two vectors of one size, not % and %", intrinsic_name ( which ), arg ( 0 )->of, arg ( 1 )->of );

				return made->of = broken_type;

			}

			return made->of = real;

		case intrinsic::CROSS: {

			const type* three = type_number ( state.types, scalar::FLOAT, 3 );

			if ( !wants ( 2 ) || !intrinsic_real ( state, arg ( 0 ) ) || !intrinsic_real ( state, arg ( 1 ) ) )
				return made->of = broken_type;

			if ( arg ( 0 )->of != three || arg ( 1 )->of != three ) {

				fail ( *state.report, made->where, "cross needs two float3" );

				return made->of = broken_type;

			}

			return made->of = three;

		}

		case intrinsic::LENGTH:
		case intrinsic::NORMALIZE:

			if ( !wants ( 1 ) || !intrinsic_real ( state, arg ( 0 ) ) )
				return made->of = broken_type;

			return made->of = which == intrinsic::LENGTH ? real : arg ( 0 )->of;

		case intrinsic::REFLECT:
		case intrinsic::REFRACT:

			if ( !wants ( which == intrinsic::REFLECT ? 2 : 3 ) || !intrinsic_real ( state, arg ( 0 ) ) || !intrinsic_real ( state, arg ( 1 ) ) )
				return made->of = broken_type;

			if ( !types_same ( arg ( 0 )->of, arg ( 1 )->of ) || arg ( 0 )->of->kind != type_kind::VECTOR ) {

				fail ( *state.report, made->where, "% needs two float vectors of one size", intrinsic_name ( which ) );

				return made->of = broken_type;

			}

			if ( which == intrinsic::REFRACT && ( !intrinsic_real ( state, arg ( 2 ) ) || arg ( 2 )->of->rows != 1 ) ) {

				fail ( *state.report, made->where, "refract's third argument is a float" );

				return made->of = broken_type;

			}

			return made->of = arg ( 0 )->of;

		case intrinsic::ANY:
		case intrinsic::ALL:

			if ( !wants ( 1 ) )
				return made->of = broken_type;

			if ( !type_is_truth ( arg ( 0 )->of ) ) {

				fail ( *state.report, made->where, "% takes bools, not %", intrinsic_name ( which ), arg ( 0 )->of );

				return made->of = broken_type;

			}

			return made->of = type_number ( state.types, scalar::BOOL, 1 );

		case intrinsic::SELECT: {

			if ( !wants ( 3 ) )
				return made->of = broken_type;

			const type* test = arg ( 0 )->of;
			const type* of = arg ( 1 )->of;

			if ( !types_same ( arg ( 1 )->of, arg ( 2 )->of ) && type_is_number ( arg ( 1 )->of ) && type_is_number ( arg ( 2 )->of ) )
				of = unify_numbers ( state, arg ( 1 ), arg ( 2 ), made->where, "select" );

			if ( !type_is_truth ( test ) || ( test->rows != 1 && test->rows != of->rows ) ) {

				fail ( *state.report, made->where, "select's first argument is a bool or a bool vector of the same size" );

				return made->of = broken_type;

			}

			return made->of = of;

		}

		case intrinsic::TRANSPOSE:
		case intrinsic::DETERMINANT:
		case intrinsic::INVERSE: {

			if ( !wants ( 1 ) )
				return made->of = broken_type;

			const type* of = arg ( 0 )->of;

			if ( of->kind != type_kind::MATRIX || of->rows != of->columns ) {

				fail ( *state.report, made->where, "% takes a square matrix, not %", intrinsic_name ( which ), of );

				return made->of = broken_type;

			}

			return made->of = which == intrinsic::DETERMINANT ? real : of;

		}

		case intrinsic::SAMPLE:
		case intrinsic::SAMPLE_LEVEL:
		case intrinsic::SAMPLE_BIAS:
		case intrinsic::SAMPLE_GRAD:
		case intrinsic::SAMPLE_COMPARE:
		case intrinsic::GATHER: {

			int32_t wanted = which == intrinsic::SAMPLE || which == intrinsic::GATHER ? 3 : which == intrinsic::SAMPLE_GRAD ? 5 : 4;

			if ( !wants ( wanted ) )
				return made->of = broken_type;

			const type* texture = arg ( 0 )->of;
			const type* filter = arg ( 1 )->of;
			bool compare = which == intrinsic::SAMPLE_COMPARE;

			if ( texture->kind != type_kind::TEXTURE || texture->depth != compare ) {

				fail ( *state.report, arg ( 0 )->where, "% needs a % texture, not %", intrinsic_name ( which ), compare ? "depth" : "color", texture );

				return made->of = broken_type;

			}

			if ( texture->shape == texture_shape::TWO_D_SAMPLES ) {

				fail ( *state.report, arg ( 0 )->where, "% cannot filter %; load reads one of its samples", intrinsic_name ( which ), texture );

				return made->of = broken_type;

			}

			if ( filter->kind != type_kind::SAMPLER || filter->compare != compare ) {

				fail ( *state.report, arg ( 1 )->where, "% needs a % here, not %", intrinsic_name ( which ), compare ? "sampler_compare" : "sampler", filter );

				return made->of = broken_type;

			}

			const type* coordinates = type_number ( state.types, scalar::FLOAT, texture_coordinates ( texture, true ) );

			if ( !convert_to ( state, arg ( 2 ), coordinates, true ) )
				return made->of = broken_type;

			if ( which == intrinsic::SAMPLE_LEVEL || which == intrinsic::SAMPLE_BIAS || which == intrinsic::SAMPLE_COMPARE )
				convert_to ( state, arg ( 3 ), real, true );

			if ( which == intrinsic::SAMPLE_GRAD ) {

				const type* step = type_number ( state.types, scalar::FLOAT, texture_coordinates ( texture, false ) );

				convert_to ( state, arg ( 3 ), step, true );
				convert_to ( state, arg ( 4 ), step, true );

			}

			if ( compare )
				return made->of = real;

			return made->of = type_number ( state.types, texture->of, 4 );

		}

		case intrinsic::LOAD: {

			const type* source = arg ( 0 )->of;
			bool image = source->kind == type_kind::IMAGE;

			if ( source->kind != type_kind::TEXTURE && !image ) {

				fail ( *state.report, made->where, "load reads a texture or an image, not %", source );

				return made->of = broken_type;

			}

			if ( !wants ( image ? 2 : 3 ) )
				return made->of = broken_type;

			convert_to ( state, arg ( 1 ), type_number ( state.types, scalar::INT, texture_coordinates ( source, true ) ), false );

			if ( !image )
				convert_to ( state, arg ( 2 ), type_number ( state.types, scalar::INT, 1 ), false );

			return made->of = type_number ( state.types, image ? image_format_scalar ( source->format ) : source->of, 4 );

		}

		case intrinsic::STORE: {

			const type* target = arg ( 0 )->of;

			if ( !wants ( 3 ) )
				return made->of = broken_type;

			if ( target->kind != type_kind::IMAGE ) {

				fail ( *state.report, made->where, "store writes an image, not %", target );

				return made->of = broken_type;

			}

			convert_to ( state, arg ( 1 ), type_number ( state.types, scalar::INT, texture_coordinates ( target, true ) ), false );
			convert_to ( state, arg ( 2 ), type_number ( state.types, image_format_scalar ( target->format ), 4 ), true );

			return made->of = state.types.nothing;

		}

		case intrinsic::SIZE:
		case intrinsic::LEVELS: {

			if ( !wants ( 1 ) )
				return made->of = broken_type;

			const type* source = arg ( 0 )->of;

			if ( source->kind != type_kind::TEXTURE && source->kind != type_kind::IMAGE ) {

				fail ( *state.report, made->where, "% takes a texture or an image, not %", intrinsic_name ( which ), source );

				return made->of = broken_type;

			}

			if ( which == intrinsic::LEVELS && source->shape == texture_shape::TWO_D_SAMPLES ) {

				fail ( *state.report, made->where, "% has one level", source );

				return made->of = broken_type;

			}

			if ( which == intrinsic::LEVELS )
				return made->of = type_number ( state.types, scalar::INT, 1 );

			int32_t dimensions = source->shape == texture_shape::CUBE ? 2 : source->shape == texture_shape::CUBE_ARRAY ? 3 : texture_coordinates ( source, true );

			return made->of = type_number ( state.types, scalar::INT, dimensions );

		}

		case intrinsic::COUNT_BITS:
		case intrinsic::FIRST_BIT_LOW:
		case intrinsic::FIRST_BIT_HIGH:
		case intrinsic::REVERSE_BITS:

			if ( !wants ( 1 ) )
				return made->of = broken_type;

			if ( !type_is_whole ( arg ( 0 )->of ) ) {

				fail ( *state.report, made->where, "% takes int or uint, not %", intrinsic_name ( which ), arg ( 0 )->of );

				return made->of = broken_type;

			}

			return made->of = arg ( 0 )->of;

		case intrinsic::AS_FLOAT:
		case intrinsic::AS_INT:
		case intrinsic::AS_UINT: {

			if ( !wants ( 1 ) )
				return made->of = broken_type;

			const type* of = arg ( 0 )->of;

			if ( !type_is_number ( of ) || of->kind == type_kind::MATRIX ) {

				fail ( *state.report, made->where, "% takes a number, not %", intrinsic_name ( which ), of );

				return made->of = broken_type;

			}

			scalar to = which == intrinsic::AS_FLOAT ? scalar::FLOAT : which == intrinsic::AS_INT ? scalar::INT : scalar::UINT;

			return made->of = type_number ( state.types, to, of->rows );

		}

		case intrinsic::IS_NAN:
		case intrinsic::IS_INF:

			if ( !wants ( 1 ) || !intrinsic_real ( state, arg ( 0 ) ) )
				return made->of = broken_type;

			return made->of = type_number ( state.types, scalar::BOOL, arg ( 0 )->of->rows );

		case intrinsic::BUFFER_COUNT:

			if ( !wants ( 1 ) )
				return made->of = broken_type;

			if ( arg ( 0 )->of->kind != type_kind::BUFFER ) {

				fail ( *state.report, made->where, "count takes a buffer, not %", arg ( 0 )->of );

				return made->of = broken_type;

			}

			return made->of = type_number ( state.types, scalar::UINT, 1 );

		default:

			fail ( *state.report, made->where, "% is not available yet", intrinsic_name ( which ) );

			return made->of = broken_type;

	}

}