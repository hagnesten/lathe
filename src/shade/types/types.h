#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/writer/writer.h"
#include "shade/program/program.h"
#include "shade/store/store.h"
#include "shade/problems/problems.h"

namespace shade {

	enum class type_kind : int32_t {

		BROKEN,
		NOTHING,
		SCALAR,
		VECTOR,
		MATRIX,
		ARRAY,
		STRUCTURE,
		BLOCK,
		BUFFER,
		TEXTURE,
		IMAGE,
		SAMPLER,
		RAY_SCENE

	};

	struct field {

		slice name;
		const type* of = nullptr;
		built_in built = built_in::NONE;
		int32_t target = -1;
		int32_t index = 0;
		int32_t words_before = 0;
		spot where;

	};

	struct type {

		type_kind kind = type_kind::BROKEN;
		scalar of = scalar::NONE;
		int32_t rows = 1;
		int32_t columns = 1;
		const type* element = nullptr;
		int32_t count = 0;
		slice name;
		field* fields = nullptr;
		int32_t field_count = 0;
		texture_shape shape = texture_shape::NONE;
		image_format format = image_format::NONE;
		bool depth = false;
		bool compare = false;
		bool writable = false;
		int32_t words = 0;
		int32_t id = 0;
		type* next = nullptr;
		spot where;

	};

	struct type_table {

		store* memory = nullptr;
		int32_t made = 0;
		type* broken = nullptr;
		type* nothing = nullptr;
		type* numbers [ 4 ] [ 4 ] = { };
		type* matrices [ 4 ] = { };
		type* derived = nullptr;

	};

	type* type_new ( type_table& table, type_kind kind );

	void types_begin ( type_table& table, store& memory );

	const type* type_number ( const type_table& table, scalar of, int32_t rows );

	const type* type_matrix ( const type_table& table, int32_t rows, int32_t columns );

	const type* type_column ( const type_table& table, const type* matrix );

	const type* type_with ( const type_table& table, const type* shape, scalar of );

	const type* type_array ( type_table& table, const type* element, int32_t count );

	const type* type_texture ( type_table& table, texture_shape shape, scalar sampled, bool depth );

	const type* type_image ( type_table& table, texture_shape shape, image_format format );

	const type* type_sampler ( type_table& table, bool compare );

	const type* type_ray_scene ( type_table& table );

	const type* type_buffer ( type_table& table, const type* element, bool writable );

	type* type_record ( type_table& table, type_kind kind, slice name, spot where );

	const type* type_plain_named ( const type_table& table, slice name );

	const field* type_field ( const type* record, slice name );

	bool type_is_number ( const type* of );

	bool type_is_whole ( const type* of );

	bool type_is_real ( const type* of );

	bool type_is_truth ( const type* of );

	bool type_is_opaque ( const type* of );

	bool type_holds_opaque ( const type* of );

	bool type_holds_truth ( const type* of );

	image_format image_format_named ( slice name );

	scalar image_format_scalar ( image_format format );

	int32_t image_format_channels ( image_format format );

	int32_t texture_shape_coordinates ( texture_shape shape );

	void type_write ( stock::writer& out, const type* of );

}