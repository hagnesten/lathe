#include "shade/types/types.h"

shade::type* shade::type_new ( type_table& table, type_kind kind ) {

	type* made = table.memory->make < type > ( );

	made->kind = kind;
	made->id = table.made++;
	made->words = 1;

	return made;

}

void shade::types_begin ( type_table& table, store& memory ) {

	table.memory = &memory;
	table.broken = type_new ( table, type_kind::BROKEN );
	table.nothing = type_new ( table, type_kind::NOTHING );
	table.nothing->words = 0;

	for ( int32_t of = 0; of < 4; of++ ) {

		for ( int32_t rows = 1; rows <= 4; rows++ ) {

			type* made = type_new ( table, rows == 1 ? type_kind::SCALAR : type_kind::VECTOR );

			made->of = static_cast < scalar > ( of + 1 );
			made->rows = rows;
			made->words = rows;
			table.numbers [ of ] [ rows - 1 ] = made;

		}

	}

	const int32_t shapes [ 4 ] [ 2 ] = { { 2, 2 }, { 3, 3 }, { 4, 4 }, { 3, 4 } };

	for ( int32_t i = 0; i < 4; i++ ) {

		type* made = type_new ( table, type_kind::MATRIX );

		made->of = scalar::FLOAT;
		made->rows = shapes [ i ] [ 0 ];
		made->columns = shapes [ i ] [ 1 ];
		made->words = made->rows * made->columns;
		table.matrices [ i ] = made;

	}

}

const shade::type* shade::type_number ( const type_table& table, scalar of, int32_t rows ) {

	if ( of < scalar::BOOL || of > scalar::FLOAT || rows < 1 || rows > 4 )
		return table.broken;

	return table.numbers [ static_cast < int32_t > ( of ) - 1 ] [ rows - 1 ];

}

const shade::type* shade::type_matrix ( const type_table& table, int32_t rows, int32_t columns ) {

	for ( int32_t i = 0; i < 4; i++ )
		if ( table.matrices [ i ]->rows == rows && table.matrices [ i ]->columns == columns )
			return table.matrices [ i ];

	return nullptr;

}

const shade::type* shade::type_column ( const type_table& table, const type* matrix ) {

	return type_number ( table, matrix->of, matrix->rows );

}

const shade::type* shade::type_with ( const type_table& table, const type* shape, scalar of ) {

	return type_number ( table, of, shape->rows );

}

const shade::type* shade::type_array ( type_table& table, const type* element, int32_t count ) {

	for ( type* each = table.derived; each; each = each->next )
		if ( each->kind == type_kind::ARRAY && each->element == element && each->count == count )
			return each;

	type* made = type_new ( table, type_kind::ARRAY );

	made->element = element;
	made->count = count;
	made->words = element->words * count;
	made->next = table.derived;
	table.derived = made;

	return made;

}

const shade::type* shade::type_texture ( type_table& table, texture_shape shape, scalar sampled, bool depth ) {

	for ( type* each = table.derived; each; each = each->next )
		if ( each->kind == type_kind::TEXTURE && each->shape == shape && each->of == sampled && each->depth == depth )
			return each;

	type* made = type_new ( table, type_kind::TEXTURE );

	made->shape = shape;
	made->of = sampled;
	made->depth = depth;
	made->next = table.derived;
	table.derived = made;

	return made;

}

const shade::type* shade::type_image ( type_table& table, texture_shape shape, image_format format ) {

	for ( type* each = table.derived; each; each = each->next )
		if ( each->kind == type_kind::IMAGE && each->shape == shape && each->format == format )
			return each;

	type* made = type_new ( table, type_kind::IMAGE );

	made->shape = shape;
	made->format = format;
	made->of = image_format_scalar ( format );
	made->next = table.derived;
	table.derived = made;

	return made;

}

const shade::type* shade::type_sampler ( type_table& table, bool compare ) {

	for ( type* each = table.derived; each; each = each->next )
		if ( each->kind == type_kind::SAMPLER && each->compare == compare )
			return each;

	type* made = type_new ( table, type_kind::SAMPLER );

	made->compare = compare;
	made->next = table.derived;
	table.derived = made;

	return made;

}

const shade::type* shade::type_ray_scene ( type_table& table ) {

	for ( type* each = table.derived; each; each = each->next )
		if ( each->kind == type_kind::RAY_SCENE )
			return each;

	type* made = type_new ( table, type_kind::RAY_SCENE );

	made->next = table.derived;
	table.derived = made;

	return made;

}

const shade::type* shade::type_buffer ( type_table& table, const type* element, bool writable ) {

	for ( type* each = table.derived; each; each = each->next )
		if ( each->kind == type_kind::BUFFER && each->element == element && each->writable == writable )
			return each;

	type* made = type_new ( table, type_kind::BUFFER );

	made->element = element;
	made->writable = writable;
	made->next = table.derived;
	table.derived = made;

	return made;

}

shade::type* shade::type_record ( type_table& table, type_kind kind, slice name, spot where ) {

	type* made = type_new ( table, kind );

	made->name = name;
	made->where = where;
	made->words = 0;

	return made;

}

const shade::type* shade::type_plain_named ( const type_table& table, slice name ) {

	const char* heads [ 4 ] = { "bool", "int", "uint", "float" };

	if ( slice_is ( name, "void" ) )
		return table.nothing;

	for ( int32_t of = 0; of < 4; of++ ) {

		int32_t head = stock::length ( heads [ of ] );

		if ( name.size < head || name.size > head + 3 || !stock::bytes_equal ( name.letters, heads [ of ], head ) )
			continue;

		if ( name.size == head )
			return table.numbers [ of ] [ 0 ];

		int32_t rows = name.letters [ head ] - '0';

		if ( rows < 2 || rows > 4 )
			continue;

		if ( name.size == head + 1 )
			return table.numbers [ of ] [ rows - 1 ];

		if ( of != 3 || name.size != head + 3 || name.letters [ head + 1 ] != 'x' )
			continue;

		return type_matrix ( table, rows, name.letters [ head + 2 ] - '0' );

	}

	return nullptr;

}

const shade::field* shade::type_field ( const type* record, slice name ) {

	for ( int32_t i = 0; i < record->field_count; i++ )
		if ( slice_same ( record->fields [ i ].name, name ) )
			return record->fields + i;

	return nullptr;

}

bool shade::type_is_number ( const type* of ) {

	return ( of->kind == type_kind::SCALAR || of->kind == type_kind::VECTOR ) && of->of != scalar::BOOL;

}

bool shade::type_is_whole ( const type* of ) {

	return ( of->kind == type_kind::SCALAR || of->kind == type_kind::VECTOR ) && ( of->of == scalar::INT || of->of == scalar::UINT );

}

bool shade::type_is_real ( const type* of ) {

	return ( of->kind == type_kind::SCALAR || of->kind == type_kind::VECTOR ) && of->of == scalar::FLOAT;

}

bool shade::type_is_truth ( const type* of ) {

	return ( of->kind == type_kind::SCALAR || of->kind == type_kind::VECTOR ) && of->of == scalar::BOOL;

}

bool shade::type_is_opaque ( const type* of ) {

	return of->kind == type_kind::TEXTURE || of->kind == type_kind::IMAGE || of->kind == type_kind::SAMPLER || of->kind == type_kind::RAY_SCENE || of->kind == type_kind::BUFFER || of->kind == type_kind::BLOCK;

}

bool shade::type_holds_opaque ( const type* of ) {

	if ( of->kind == type_kind::ARRAY )
		return type_holds_opaque ( of->element );

	if ( of->kind == type_kind::STRUCTURE) {

		for ( int32_t i = 0; i < of->field_count; i++ )
			if ( type_holds_opaque ( of->fields [ i ].of ) )
				return true;

		return false;

	}

	return type_is_opaque ( of );

}

bool shade::type_holds_truth ( const type* of ) {

	if ( of->kind == type_kind::ARRAY )
		return type_holds_truth ( of->element );

	if ( of->kind == type_kind::STRUCTURE) {

		for ( int32_t i = 0; i < of->field_count; i++ )
			if ( type_holds_truth ( of->fields [ i ].of ) )
				return true;

		return false;

	}

	return type_is_truth ( of );

}

shade::image_format shade::image_format_named ( slice name ) {

	for ( int32_t i = 1; i < static_cast < int32_t > ( image_format::COUNT ); i++ )
		if ( slice_is ( name, image_format_name ( static_cast < image_format > ( i ) ) ) )
			return static_cast < image_format > ( i );

	return image_format::NONE;

}

shade::scalar shade::image_format_scalar ( image_format format ) {

	const char* name = image_format_name ( format );
	int32_t size = stock::length ( name );

	if ( size >= 2 && name [ size - 2 ] == 'u' && name [ size - 1 ] == 'i' )
		return scalar::UINT;

	if ( size >= 1 && name [ size - 1 ] == 'i' )
		return scalar::INT;

	return format == image_format::NONE ? scalar::NONE : scalar::FLOAT;

}

int32_t shade::image_format_channels ( image_format format ) {

	const char* name = image_format_name ( format );

	if ( format == image_format::NONE )
		return 0;

	if ( format == image_format::RG11B10F )
		return 3;

	if ( name [ 1 ] != 'g' )
		return 1;

	return name [ 2 ] == 'b' ? 4 : 2;

}

int32_t shade::texture_shape_coordinates ( texture_shape shape ) {

	const int32_t counts [ static_cast < int32_t > ( texture_shape::COUNT ) ] = { 0, 2, 3, 3, 3, 4, 2 };

	return counts [ static_cast < int32_t > ( shape ) ];

}

void shade::type_write ( stock::writer& out, const type* of ) {

	if ( !of ) {

		out.add ( "nothing" );

		return;

	}

	switch ( of->kind ) {

		case type_kind::BROKEN:
			out.add ( "an unknown type" );
			break;

		case type_kind::NOTHING:
			out.add ( "void" );
			break;

		case type_kind::SCALAR:
			out.add ( scalar_name ( of->of ) );
			break;

		case type_kind::VECTOR:
			out.add ( scalar_name ( of->of ) ).number ( of->rows );
			break;

		case type_kind::MATRIX:
			out.add ( "float" ).number ( of->rows ).letter ( 'x' ).number ( of->columns );
			break;

		case type_kind::ARRAY:
			type_write ( out, of->element );
			out.add ( " [ " ).number ( of->count ).add ( " ]" );
			break;

		case type_kind::STRUCTURE:
			out.add ( of->name.letters, of->name.size );
			break;

		case type_kind::BLOCK:
			out.add ( "uniform " ).add ( of->name.letters, of->name.size );
			break;

		case type_kind::BUFFER:
			out.add ( of->writable ? "rw_buffer < " : "buffer < " );
			type_write ( out, of->element );
			out.add ( " >" );
			break;

		case type_kind::TEXTURE: {

			const char* plain [ static_cast < int32_t > ( texture_shape::COUNT ) ] = { "texture", "texture2d", "texture2d_array", "texture3d", "texture_cube", "texture_cube_array", "texture2d_samples" };
			const char* deep [ static_cast < int32_t > ( texture_shape::COUNT ) ] = { "depth", "depth2d", "depth2d_array", "depth3d", "depth_cube", "depth_cube_array", "depth2d_samples" };

			out.add ( ( of->depth ? deep : plain ) [ static_cast < int32_t > ( of->shape ) ] );

			if ( !of->depth && of->of != scalar::FLOAT )
				out.add ( " < " ).add ( scalar_name ( of->of ) ).add ( " >" );

			break;

		}

		case type_kind::IMAGE:
			out.add ( of->shape == texture_shape::THREE_D ? "image3d < " : of->shape == texture_shape::TWO_D_ARRAY ? "image2d_array < " : "image2d < " ).add ( image_format_name ( of->format ) ).add ( " >" );
			break;

		case type_kind::SAMPLER:
			out.add ( of->compare ? "sampler_compare" : "sampler" );
			break;

		case type_kind::RAY_SCENE:
			out.add ( "ray_scene" );
			break;

	}

}