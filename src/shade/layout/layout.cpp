#include "shade/layout/layout.h"
#include "stock/essentials/basics/basics.h"

int32_t shade::layout_round ( int32_t value, int32_t step ) {

	return step <= 1 ? value : ( value + step - 1 ) / step * step;

}

shade::place shade::layout_place ( const type* of, bool packed ) {

	place made;

	if ( !of )
		return made;

	switch ( of->kind ) {

		case type_kind::SCALAR:

			made.size = 4;
			made.align = 4;

			return made;

		case type_kind::VECTOR:

			made.size = 4 * of->rows;
			made.align = of->rows == 2 ? 8 : 16;

			return made;

		case type_kind::MATRIX: {

			if ( of->rows == 3 && of->columns == 4 ) {

				made.by_rows = true;
				made.matrix_stride = 16;
				made.size = 48;
				made.align = 16;

				return made;

			}

			int32_t column_align = of->rows == 2 ? 8 : 16;

			made.matrix_stride = packed ? layout_round ( 4 * of->rows, column_align ) : 16;
			made.size = made.matrix_stride * of->columns;
			made.align = packed ? column_align : 16;

			return made;

		}

		case type_kind::ARRAY: {

			place element = layout_place ( of->element, packed );

			made.stride = layout_round ( element.size, element.align );
			made.align = element.align;

			if ( !packed ) {

				made.stride = layout_round ( made.stride, 16 );
				made.align = stock::max ( made.align, 16 );

			}

			made.size = made.stride * of->count;

			return made;

		}

		case type_kind::STRUCTURE:
		case type_kind::BLOCK: {

			int32_t cursor = 0;

			for ( int32_t i = 0; i < of->field_count; i++ ) {

				place inner = layout_place ( of->fields [ i ].of, packed );

				cursor = layout_round ( cursor, inner.align ) + inner.size;
				made.align = stock::max ( made.align, inner.align );

			}

			if ( !packed )
				made.align = stock::max ( made.align, 16 );

			made.size = layout_round ( cursor, made.align );

			return made;

		}

		default:

			return made;

	}

}

int32_t shade::layout_offset ( const type* record, int32_t member, bool packed ) {

	int32_t cursor = 0;

	for ( int32_t i = 0; i < record->field_count; i++ ) {

		place inner = layout_place ( record->fields [ i ].of, packed );

		cursor = layout_round ( cursor, inner.align );

		if ( i == member )
			return cursor;

		cursor += inner.size;

	}

	return cursor;

}

shade::numeric shade::numeric_of ( const type* of ) {

	numeric made;

	if ( of && ( of->kind == type_kind::SCALAR || of->kind == type_kind::VECTOR || of->kind == type_kind::MATRIX ) ) {

		made.of = of->of;
		made.rows = of->rows;
		made.columns = of->columns;

	}

	return made;

}

void shade::layout_member_one ( const type* of, slice name, int32_t offset, bool packed, member& into ) {

	place spot_place = layout_place ( of, packed );
	const type* inner = of;

	into.name = stock::text ( name.letters, name.size );
	into.offset = offset;
	into.size = spot_place.size;
	into.matrix_stride = spot_place.matrix_stride;
	into.by_rows = spot_place.by_rows;

	if ( of->kind == type_kind::ARRAY ) {

		into.count = of->count;
		into.stride = spot_place.stride;
		inner = of->element;

	}

	into.type = numeric_of ( inner );

	if ( inner->kind == type_kind::STRUCTURE ) {

		into.type_name = stock::text ( inner->name.letters, inner->name.size );
		layout_members ( inner, packed, into.members );

	} else if ( inner->kind != type_kind::ARRAY ) {

		stock::writer written;

		type_write ( written, inner );
		into.type_name = written.take ( );

	}

}

void shade::layout_members ( const type* record, bool packed, stock::list < member >& into ) {

	for ( int32_t i = 0; i < record->field_count; i++ ) {

		member made;

		layout_member_one ( record->fields [ i ].of, record->fields [ i ].name, layout_offset ( record, i, packed ), packed, made );
		into.push ( stock::move ( made ) );

	}

}

void shade::layout_values_of ( const type* of, slice name, built_in built, bool output, stage stage_of, const stock::list < stage_value >* previous, stock::list < stage_value >& into ) {

	auto add = [ & ] ( slice value_name, const type* value_type, built_in value_built, int32_t target ) {

		stage_value made;

		made.name = stock::text ( value_name.letters, value_name.size );
		made.type = numeric_of ( value_type );
		made.built = value_built;

		if ( value_built == built_in::NONE ) {

			int32_t location = target;

			if ( location < 0 ) {

				location = 0;

				for ( const stage_value& each : into )
					if ( each.built == built_in::NONE )
						location = stock::max ( location, each.location + 1 );

			}

			if ( !output && previous ) {

				for ( const stage_value& each : *previous )
					if ( each.built == built_in::NONE && each.name == made.name )
						location = each.location;

			}

			made.location = location;

		}

		into.push ( stock::move ( made ) );

	};

	if ( of->kind == type_kind::STRUCTURE ) {

		for ( int32_t i = 0; i < of->field_count; i++ ) {

			const field& each = of->fields [ i ];

			add ( each.name, each.of, each.built, each.target );

		}

		return;

	}

	if ( of->kind == type_kind::NOTHING || of->kind == type_kind::BROKEN )
		return;

	if ( output && built == built_in::NONE && stage_of == stage::VERTEX )
		built = built_in::POSITION;

	add ( name, of, built, output && stage_of == stage::PIXEL && built == built_in::NONE ? 0 : -1 );

}

void shade::layout_stage_values ( function* entry, const request& from, reflection& into ) {

	for ( int32_t i = 0; i < entry->parameter_count; i++ ) {

		variable* parameter = entry->parameters [ i ];

		layout_values_of ( parameter->of, parameter->name, parameter->built, false, entry->of, from.previous, into.inputs );

	}

	layout_values_of ( entry->returns, slice_of ( entry->of == stage::PIXEL ? "target0" : "position" ), entry->return_built, true, entry->of, nullptr, into.outputs );

}

int32_t shade::frequency_set ( frequency of ) {

	return static_cast < int32_t > ( of );

}

void shade::layout_program ( checker& state, function* entry, const request& from, reflection& into, problems& report ) {

	stock::list < variable* > ordered;
	int32_t next_binding [ SHADE_SET_COUNT ] = { 0, 0, 0, 0 };
	bool constants_given = false;

	for ( variable* each = state.globals; each; each = each->next )
		ordered.insert ( 0, each );

	into.of = entry->of;
	into.entry = stock::text ( entry->name.letters, entry->name.size );

	for ( int32_t i = 0; i < 3; i++ )
		into.group [ i ] = entry->of == stage::COMPUTE ? entry->group [ i ] : 0;

	for ( variable* each : ordered ) {

		if ( each->kind == variable_kind::OPTION ) {

			option made;

			made.name = stock::text ( each->name.letters, each->name.size );
			made.type = each->of->of;
			made.value = static_cast < int32_t > ( each->value );
			into.options.push ( stock::move ( made ) );

			continue;

		}

		if ( each->kind != variable_kind::RESOURCE )
			continue;

		resource made;

		made.name = stock::text ( each->name.letters, each->name.size );
		made.kind = each->resource;
		made.used = each->used;

		if ( each->resource == resource_kind::UNIFORM && each->tag == frequency::DRAW && !constants_given && layout_place ( each->of, false ).size <= SHADE_DRAW_CONSTANTS_MOST ) {

			made.kind = resource_kind::DRAW_CONSTANTS;
			each->resource = resource_kind::DRAW_CONSTANTS;
			constants_given = true;

		} else {

			int32_t set = frequency_set ( each->tag );

			each->set = set;
			each->binding = next_binding [ set ]++;
			made.set = each->set;
			made.binding = each->binding;

		}

		const type* of = each->of;

		if ( of->kind == type_kind::ARRAY ) {

			made.count = of->count;
			of = of->element;

		}

		switch ( of->kind ) {

			case type_kind::BLOCK:

				made.size = layout_place ( of, false ).size;
				layout_members ( of, false, made.members );

				break;

			case type_kind::BUFFER: {

				const type* element = of->element;
				place inner = layout_place ( element, true );

				made.size = layout_round ( inner.size, inner.align );
				made.element = numeric_of ( element );

				if ( element->kind == type_kind::STRUCTURE ) {

					made.element_name = stock::text ( element->name.letters, element->name.size );
					layout_members ( element, true, made.members );

				}

				break;

			}

			case type_kind::TEXTURE:

				made.shape = of->shape;
				made.sampled = of->of;

				break;

			case type_kind::IMAGE:

				made.shape = of->shape;
				made.format = of->format;
				made.sampled = image_format_scalar ( of->format );

				break;

			default:

				break;

		}

		into.resources.push ( stock::move ( made ) );

	}

	layout_stage_values ( entry, from, into );

	for ( const stage_value& each : into.inputs )
		if ( each.built == built_in::NONE && each.location >= 16 )
			fail ( report, entry->where, "% has more than 16 inputs", entry->name );

}