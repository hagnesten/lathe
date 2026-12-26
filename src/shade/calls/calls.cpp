#include "shade/calls/calls.h"
#include "shade/expressions/expressions.h"

const char* shade::intrinsic_name ( intrinsic of ) {

	const char* names [ static_cast < int32_t > ( intrinsic::COUNT ) ] = { "", "abs", "sign", "floor", "ceil", "round", "trunc", "fract", "min", "max", "clamp", "saturate", "lerp", "step", "smoothstep", "sqrt", "rsqrt", "pow", "exp", "exp2", "log", "log2", "sin", "cos", "tan", "asin", "acos", "atan", "atan2", "sinh", "cosh", "tanh", "mod", "fmod", "dot", "cross", "length", "distance", "normalize", "reflect", "refract", "any", "all", "select", "transpose", "determinant", "inverse", "ddx", "ddy", "fwidth", "sample", "sample_level", "sample_bias", "sample_grad", "sample_compare", "load", "store", "size", "levels", "gather", "count_bits", "first_bit_low", "first_bit_high", "reverse_bits", "as_float", "as_int", "as_uint", "is_nan", "is_inf", "count", "trace", "blocked", "atomic_add", "atomic_max", "atomic_or" };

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

		case intrinsic::TRACE:
		case intrinsic::BLOCKED:
			return call_shape::RAY;

		case intrinsic::ATOMIC_ADD:
		case intrinsic::ATOMIC_MAX:
		case intrinsic::ATOMIC_OR:
			return call_shape::ATOMIC;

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

	intrinsic_call call { state, slot, which, 0 };
	bool broken = false;

	for ( node** at = &call.made->first; *at; at = &( *at )->next ) {

		broken = check_expression ( state, *at )->kind == type_kind::BROKEN || broken;
		call.count++;

	}

	call.made->kind = node_kind::INTRINSIC;
	call.made->intrinsic = static_cast < int32_t > ( which );

	if ( broken )
		return call.made->of = state.types.broken;

	if ( intrinsic_pixel_only ( which ) && state.current )
		state.current->pixel_only = true;

	return call.made->of = intrinsic_result ( call );

}

const shade::type* shade::intrinsic_result ( intrinsic_call& call ) {

	switch ( intrinsic_shape ( call.which ) ) {

		case call_shape::NUMBER: return intrinsic_number_result ( call );
		case call_shape::REAL: return intrinsic_real_result ( call );
		case call_shape::WHOLE: return intrinsic_whole_result ( call );
		case call_shape::VECTOR: return intrinsic_vector_result ( call );
		case call_shape::MATRIX: return intrinsic_matrix_result ( call );
		case call_shape::TEXTURE: return intrinsic_texture_result ( call );
		case call_shape::RAY: return intrinsic_ray_result ( call );
		case call_shape::ATOMIC: return intrinsic_atomic_result ( call );
		default: return intrinsic_other_result ( call );

	}

}

bool shade::intrinsic_call::wants ( int32_t number ) {

	if ( count == number )
		return true;

	fail ( *state.report, made->where, "% takes % arguments, not %", intrinsic_name ( which ), number, count );

	return false;

}

shade::node*& shade::intrinsic_call::argument ( int32_t index ) {

	node** at = &made->first;

	for ( int32_t i = 0; i < index; i++ )
		at = &( *at )->next;

	return *at;

}

bool shade::intrinsic_call::reals ( int32_t number ) {

	if ( !wants ( number ) )
		return false;

	for ( int32_t i = 0; i < number; i++ )
		if ( !intrinsic_real ( state, argument ( i ) ) )
			return false;

	return true;

}

const shade::type* shade::intrinsic_number_result ( intrinsic_call& call ) {

	checker& state = call.state;
	const char* name = intrinsic_name ( call.which );

	if ( !call.wants ( intrinsic_arguments ( call.which ) ) )
		return state.types.broken;

	if ( call.which == intrinsic::MIN || call.which == intrinsic::MAX )
		return unify_numbers ( state, call.argument ( 0 ), call.argument ( 1 ), call.made->where, name );

	if ( call.which == intrinsic::CLAMP ) {

		const type* of = unify_numbers ( state, call.argument ( 0 ), call.argument ( 1 ), call.made->where, name );

		if ( of->kind == type_kind::BROKEN )
			return of;

		of = unify_numbers ( state, call.argument ( 0 ), call.argument ( 2 ), call.made->where, name );

		if ( of->kind != type_kind::BROKEN && !types_same ( call.argument ( 1 )->of, of ) )
			convert_to ( state, call.argument ( 1 ), of, true );

		return of;

	}

	const type* of = call.argument ( 0 )->of;

	if ( !type_is_number ( of ) || of->kind == type_kind::MATRIX || of->of == scalar::UINT ) {

		fail ( *state.report, call.made->where, "% takes a float or int, not %", name, of );

		return state.types.broken;

	}

	return of;

}

const shade::type* shade::intrinsic_real_result ( intrinsic_call& call ) {

	int32_t number = intrinsic_arguments ( call.which );

	if ( !call.reals ( number ) )
		return call.state.types.broken;

	if ( number == 3 )
		return intrinsic_blend_result ( call );

	if ( number == 2 )
		return unify_numbers ( call.state, call.argument ( 0 ), call.argument ( 1 ), call.made->where, intrinsic_name ( call.which ) );

	return call.argument ( 0 )->of;

}

const shade::type* shade::intrinsic_blend_result ( intrinsic_call& call ) {

	const type* of = call.argument ( call.which == intrinsic::LERP ? 0 : 2 )->of;

	for ( int32_t i = 0; i < 3; i++ ) {

		node*& argument = call.argument ( i );

		if ( argument->of->rows == of->rows )
			continue;

		if ( argument->of->rows == 1 && of->rows > 1 ) {

			argument = convert_node ( call.state, argument, of );

		} else if ( of->rows == 1 && argument->of->rows > 1 ) {

			of = argument->of;
			i = -1;

		} else {

			fail ( *call.state.report, call.made->where, "% needs matching sizes", intrinsic_name ( call.which ) );

			return call.state.types.broken;

		}

	}

	return of;

}

const shade::type* shade::intrinsic_whole_result ( intrinsic_call& call ) {

	if ( !call.wants ( 1 ) )
		return call.state.types.broken;

	const type* of = call.argument ( 0 )->of;

	if ( !type_is_whole ( of ) ) {

		fail ( *call.state.report, call.made->where, "% takes int or uint, not %", intrinsic_name ( call.which ), of );

		return call.state.types.broken;

	}

	return of;

}

const shade::type* shade::intrinsic_vector_result ( intrinsic_call& call ) {

	checker& state = call.state;

	switch ( call.which ) {

		case intrinsic::REFLECT:
		case intrinsic::REFRACT:
			return intrinsic_bounce_result ( call );

		case intrinsic::ANY:
		case intrinsic::ALL:
		case intrinsic::SELECT:
			return intrinsic_truth_result ( call );

		default:
			break;

	}

	int32_t number = intrinsic_arguments ( call.which );

	if ( !call.reals ( number ) )
		return state.types.broken;

	const type* first = call.argument ( 0 )->of;

	if ( call.which == intrinsic::CROSS ) {

		const type* three = type_number ( state.types, scalar::FLOAT, 3 );

		if ( first != three || call.argument ( 1 )->of != three ) {

			fail ( *state.report, call.made->where, "cross needs two float3" );

			return state.types.broken;

		}

		return three;

	}

	if ( number == 2 && !types_same ( first, call.argument ( 1 )->of ) ) {

		fail ( *state.report, call.made->where, "% needs two vectors of one size, not % and %", intrinsic_name ( call.which ), first, call.argument ( 1 )->of );

		return state.types.broken;

	}

	return call.which == intrinsic::NORMALIZE ? first : type_number ( state.types, scalar::FLOAT, 1 );

}

const shade::type* shade::intrinsic_bounce_result ( intrinsic_call& call ) {

	checker& state = call.state;

	if ( !call.wants ( intrinsic_arguments ( call.which ) ) || !intrinsic_real ( state, call.argument ( 0 ) ) || !intrinsic_real ( state, call.argument ( 1 ) ) )
		return state.types.broken;

	const type* of = call.argument ( 0 )->of;

	if ( !types_same ( of, call.argument ( 1 )->of ) || of->kind != type_kind::VECTOR ) {

		fail ( *state.report, call.made->where, "% needs two float vectors of one size", intrinsic_name ( call.which ) );

		return state.types.broken;

	}

	if ( call.which == intrinsic::REFRACT && ( !intrinsic_real ( state, call.argument ( 2 ) ) || call.argument ( 2 )->of->rows != 1 ) ) {

		fail ( *state.report, call.made->where, "refract's third argument is a float" );

		return state.types.broken;

	}

	return of;

}

const shade::type* shade::intrinsic_truth_result ( intrinsic_call& call ) {

	checker& state = call.state;

	if ( !call.wants ( intrinsic_arguments ( call.which ) ) )
		return state.types.broken;

	const type* test = call.argument ( 0 )->of;

	if ( call.which != intrinsic::SELECT ) {

		if ( !type_is_truth ( test ) ) {

			fail ( *state.report, call.made->where, "% takes bools, not %", intrinsic_name ( call.which ), test );

			return state.types.broken;

		}

		return type_number ( state.types, scalar::BOOL, 1 );

	}

	node*& yes = call.argument ( 1 );
	const type* of = yes->of;
	const type* other = call.argument ( 2 )->of;

	if ( !types_same ( of, other ) && type_is_number ( of ) && type_is_number ( other ) )
		of = unify_numbers ( state, yes, call.argument ( 2 ), call.made->where, "select" );

	if ( !type_is_truth ( test ) || ( test->rows != 1 && test->rows != of->rows ) ) {

		fail ( *state.report, call.made->where, "select's first argument is a bool or a bool vector of the same size" );

		return state.types.broken;

	}

	return of;

}

const shade::type* shade::intrinsic_matrix_result ( intrinsic_call& call ) {

	checker& state = call.state;

	if ( !call.wants ( 1 ) )
		return state.types.broken;

	const type* of = call.argument ( 0 )->of;

	if ( of->kind != type_kind::MATRIX || of->rows != of->columns ) {

		fail ( *state.report, call.made->where, "% takes a square matrix, not %", intrinsic_name ( call.which ), of );

		return state.types.broken;

	}

	return call.which == intrinsic::DETERMINANT ? type_number ( state.types, scalar::FLOAT, 1 ) : of;

}

const shade::type* shade::intrinsic_texture_result ( intrinsic_call& call ) {

	switch ( call.which ) {

		case intrinsic::LOAD: return intrinsic_load_result ( call );
		case intrinsic::STORE: return intrinsic_store_result ( call );

		case intrinsic::SIZE:
		case intrinsic::LEVELS:
		case intrinsic::BUFFER_COUNT:
			return intrinsic_extent_result ( call );

		default: return intrinsic_sample_result ( call );

	}

}

const shade::type* shade::intrinsic_sample_result ( intrinsic_call& call ) {

	checker& state = call.state;
	intrinsic which = call.which;
	const char* name = intrinsic_name ( which );
	bool compare = which == intrinsic::SAMPLE_COMPARE;

	if ( !call.wants ( which == intrinsic::SAMPLE || which == intrinsic::GATHER ? 3 : which == intrinsic::SAMPLE_GRAD ? 5 : 4 ) )
		return state.types.broken;

	const type* texture = call.argument ( 0 )->of;
	const type* filter = call.argument ( 1 )->of;

	if ( texture->kind != type_kind::TEXTURE || texture->depth != compare ) {

		fail ( *state.report, call.argument ( 0 )->where, "% needs a % texture, not %", name, compare ? "depth" : "color", texture );

		return state.types.broken;

	}

	if ( texture->shape == texture_shape::TWO_D_SAMPLES ) {

		fail ( *state.report, call.argument ( 0 )->where, "% cannot filter %; load reads one of its samples", name, texture );

		return state.types.broken;

	}

	if ( filter->kind != type_kind::SAMPLER || filter->compare != compare ) {

		fail ( *state.report, call.argument ( 1 )->where, "% needs a % here, not %", name, compare ? "sampler_compare" : "sampler", filter );

		return state.types.broken;

	}

	const type* real = type_number ( state.types, scalar::FLOAT, 1 );

	if ( !convert_to ( state, call.argument ( 2 ), type_number ( state.types, scalar::FLOAT, texture_coordinates ( texture, true ) ), true ) )
		return state.types.broken;

	if ( which == intrinsic::SAMPLE_LEVEL || which == intrinsic::SAMPLE_BIAS || compare )
		convert_to ( state, call.argument ( 3 ), real, true );

	if ( which == intrinsic::SAMPLE_GRAD ) {

		const type* step = type_number ( state.types, scalar::FLOAT, texture_coordinates ( texture, false ) );

		convert_to ( state, call.argument ( 3 ), step, true );
		convert_to ( state, call.argument ( 4 ), step, true );

	}

	return compare ? real : type_number ( state.types, texture->of, 4 );

}

const shade::type* shade::intrinsic_load_result ( intrinsic_call& call ) {

	checker& state = call.state;

	if ( call.count == 0 && !call.wants ( 3 ) )
		return state.types.broken;

	const type* source = call.argument ( 0 )->of;
	bool image = source->kind == type_kind::IMAGE;

	if ( source->kind != type_kind::TEXTURE && !image ) {

		fail ( *state.report, call.made->where, "load reads a texture or an image, not %", source );

		return state.types.broken;

	}

	if ( !call.wants ( image ? 2 : 3 ) )
		return state.types.broken;

	convert_to ( state, call.argument ( 1 ), type_number ( state.types, scalar::INT, texture_coordinates ( source, true ) ), false );

	if ( !image )
		convert_to ( state, call.argument ( 2 ), type_number ( state.types, scalar::INT, 1 ), false );

	return type_number ( state.types, image ? image_format_scalar ( source->format ) : source->of, 4 );

}

const shade::type* shade::intrinsic_store_result ( intrinsic_call& call ) {

	checker& state = call.state;

	if ( !call.wants ( 3 ) )
		return state.types.broken;

	const type* target = call.argument ( 0 )->of;

	if ( target->kind != type_kind::IMAGE ) {

		fail ( *state.report, call.made->where, "store writes an image, not %", target );

		return state.types.broken;

	}

	convert_to ( state, call.argument ( 1 ), type_number ( state.types, scalar::INT, texture_coordinates ( target, true ) ), false );
	convert_to ( state, call.argument ( 2 ), type_number ( state.types, image_format_scalar ( target->format ), 4 ), true );

	return state.types.nothing;

}

const shade::type* shade::intrinsic_extent_result ( intrinsic_call& call ) {

	checker& state = call.state;

	if ( !call.wants ( 1 ) )
		return state.types.broken;

	const type* source = call.argument ( 0 )->of;

	if ( call.which == intrinsic::BUFFER_COUNT ) {

		if ( source->kind != type_kind::BUFFER ) {

			fail ( *state.report, call.made->where, "count takes a buffer, not %", source );

			return state.types.broken;

		}

		return type_number ( state.types, scalar::UINT, 1 );

	}

	if ( source->kind != type_kind::TEXTURE && source->kind != type_kind::IMAGE ) {

		fail ( *state.report, call.made->where, "% takes a texture or an image, not %", intrinsic_name ( call.which ), source );

		return state.types.broken;

	}

	if ( call.which == intrinsic::LEVELS && source->shape == texture_shape::TWO_D_SAMPLES ) {

		fail ( *state.report, call.made->where, "% has one level", source );

		return state.types.broken;

	}

	int32_t numbers = 1;

	if ( call.which == intrinsic::SIZE )
		numbers = source->shape == texture_shape::CUBE ? 2 : source->shape == texture_shape::CUBE_ARRAY ? 3 : texture_coordinates ( source, true );

	return type_number ( state.types, scalar::INT, numbers );

}

const shade::type* shade::intrinsic_ray_result ( intrinsic_call& call ) {

	checker& state = call.state;
	const int32_t rows [ 4 ] = { 3, 1, 3, 1 };

	if ( !call.wants ( 5 ) )
		return state.types.broken;

	const type* scene = call.argument ( 0 )->of;

	if ( scene->kind != type_kind::RAY_SCENE ) {

		fail ( *state.report, call.argument ( 0 )->where, "% needs a ray_scene here, not %", intrinsic_name ( call.which ), scene );

		return state.types.broken;

	}

	for ( int32_t i = 0; i < 4; i++ )
		if ( !convert_to ( state, call.argument ( i + 1 ), type_number ( state.types, scalar::FLOAT, rows [ i ] ), true ) )
			return state.types.broken;

	return call.which == intrinsic::TRACE ? type_number ( state.types, scalar::UINT, 4 ) : type_number ( state.types, scalar::BOOL, 1 );

}

const shade::type* shade::intrinsic_atomic_result ( intrinsic_call& call ) {

	checker& state = call.state;
	const type* natural = type_number ( state.types, scalar::UINT, 1 );

	if ( !call.wants ( 2 ) )
		return state.types.broken;

	const node* root = call.argument ( 0 );
	bool whole = type_is_number ( root->of ) && root->of->kind != type_kind::MATRIX && root->of->rows == 1 && root->of->of == scalar::UINT;

	while ( root && ( root->kind == node_kind::MEMBER || ( root->kind == node_kind::INDEX && root->first->of->kind != type_kind::BUFFER ) ) )
		root = root->first;

	if ( !whole || !root || root->kind != node_kind::INDEX || !root->first->of->writable ) {

		fail ( *state.report, call.argument ( 0 )->where, "% changes a uint inside a rw_buffer, not %", intrinsic_name ( call.which ), call.argument ( 0 )->of );

		return state.types.broken;

	}

	return convert_to ( state, call.argument ( 1 ), natural, false ) ? natural : state.types.broken;

}

const shade::type* shade::intrinsic_other_result ( intrinsic_call& call ) {

	checker& state = call.state;

	if ( call.which == intrinsic::IS_NAN || call.which == intrinsic::IS_INF )
		return call.reals ( 1 ) ? type_number ( state.types, scalar::BOOL, call.argument ( 0 )->of->rows ) : state.types.broken;

	if ( !call.wants ( 1 ) )
		return state.types.broken;

	const type* of = call.argument ( 0 )->of;

	if ( !type_is_number ( of ) || of->kind == type_kind::MATRIX ) {

		fail ( *state.report, call.made->where, "% takes a number, not %", intrinsic_name ( call.which ), of );

		return state.types.broken;

	}

	scalar to = call.which == intrinsic::AS_FLOAT ? scalar::FLOAT : call.which == intrinsic::AS_INT ? scalar::INT : scalar::UINT;

	return type_number ( state.types, to, of->rows );

}