#include "shade/processor/memory/memory.h"
#include "shade/spirv/words/words.h"
#include "stock/memory/bytes/bytes.h"

const uint32_t* shade::processor_value ( const processor_run& run, const processor_lane& lane, uint32_t id ) {

	const processor_module& module = *run.module;
	int32_t at = id < module.bound ? module.value_at [ static_cast < int32_t > ( id ) ] : -1;

	return lane.values.data ( ) + ( at < 0 ? module.value_words : at );

}

uint32_t* shade::processor_result ( processor_run& run, processor_lane& lane, uint32_t id ) {

	const processor_module& module = *run.module;
	int32_t at = id < module.bound ? module.value_at [ static_cast < int32_t > ( id ) ] : -1;

	return lane.values.data ( ) + ( at < 0 ? module.value_words : at );

}

int32_t shade::processor_whole ( const processor_run& run, const processor_lane& lane, uint32_t id ) {

	return static_cast < int32_t > ( processor_value ( run, lane, id ) [ 0 ] );

}

bool shade::processor_space_bytes ( processor_run& run, uint32_t space, uint8_t*& bytes, int64_t& size, bool& writable ) {

	const processor_module& module = *run.module;
	int32_t variable = static_cast < int32_t > ( space ) - 1;

	bytes = nullptr;
	size = 0;
	writable = false;

	if ( variable < 0 || variable >= module.variables.count ( ) )
		return false;

	uint32_t storage = module.variables [ variable ].storage;

	if ( storage == SPIRV_STORAGE_PUSH_CONSTANT ) {

		bytes = const_cast < uint8_t* > ( run.bound->draw_data );
		size = run.bound->draw_data_size;

		return bytes != nullptr;

	}

	int32_t resource = run.resource_of [ variable ];

	if ( resource < 0 || ( storage != SPIRV_STORAGE_UNIFORM && storage != SPIRV_STORAGE_STORAGE_BUFFER ) )
		return false;

	const processor_buffer& buffer = run.bound->buffers [ resource ];

	bytes = buffer.bytes;
	size = buffer.size;
	writable = storage == SPIRV_STORAGE_STORAGE_BUFFER;

	return bytes != nullptr;

}

uint32_t shade::processor_read_word ( const uint8_t* bytes, int64_t size, int64_t offset ) {

	uint32_t value = 0;

	if ( bytes && offset >= 0 && offset + 4 <= size )
		stock::bytes_copy ( &value, bytes + offset, 4 );

	return value;

}

void shade::processor_write_word ( uint8_t* bytes, int64_t size, int64_t offset, uint32_t value ) {

	if ( bytes && offset >= 0 && offset + 4 <= size )
		stock::bytes_copy ( bytes + offset, &value, 4 );

}

void shade::processor_read_laid ( const processor_module& module, uint32_t type, const uint8_t* bytes, int64_t size, int64_t offset, int32_t matrix_stride, uint32_t flags, uint32_t* out ) {

	const processor_type& shape = processor_type_at ( module, type );
	int32_t stride = matrix_stride > 0 ? matrix_stride : 16;

	switch ( shape.kind ) {

		case processor_kind::BOOL:
		case processor_kind::INT:
		case processor_kind::UINT:
		case processor_kind::FLOAT:

			out [ 0 ] = processor_read_word ( bytes, size, offset );

			break;

		case processor_kind::VECTOR: {

			int32_t step = ( flags & PROCESSOR_COLUMN_OF_ROWS ) ? stride : 4;

			for ( int32_t i = 0; i < shape.rows; i++ )
				out [ i ] = processor_read_word ( bytes, size, offset + static_cast < int64_t > ( i ) * step );

			break;

		}

		case processor_kind::MATRIX:

			for ( int32_t c = 0; c < shape.columns; c++ )
				for ( int32_t r = 0; r < shape.rows; r++ )
					out [ c * shape.rows + r ] = processor_read_word ( bytes, size, offset + ( ( flags & PROCESSOR_ROW_MAJOR ) ? static_cast < int64_t > ( r ) * stride + c * 4 : static_cast < int64_t > ( c ) * stride + r * 4 ) );

			break;

		case processor_kind::ARRAY: {

			int32_t each = processor_type_at ( module, shape.element ).words;

			for ( int32_t i = 0; i < shape.count; i++ )
				processor_read_laid ( module, shape.element, bytes, size, offset + static_cast < int64_t > ( i ) * shape.stride, matrix_stride, flags, out + i * each );

			break;

		}

		case processor_kind::STRUCTURE:

			for ( int32_t m = 0; m < shape.count; m++ ) {

				const processor_member& member = module.members [ shape.first_member + m ];

				processor_read_laid ( module, member.type, bytes, size, offset + member.offset, member.matrix_stride, member.row_major ? PROCESSOR_ROW_MAJOR : 0u, out + member.plain );

			}

			break;

		default:

			break;

	}

}

void shade::processor_write_laid ( const processor_module& module, uint32_t type, uint8_t* bytes, int64_t size, int64_t offset, int32_t matrix_stride, uint32_t flags, const uint32_t* in ) {

	const processor_type& shape = processor_type_at ( module, type );
	int32_t stride = matrix_stride > 0 ? matrix_stride : 16;

	switch ( shape.kind ) {

		case processor_kind::BOOL:
		case processor_kind::INT:
		case processor_kind::UINT:
		case processor_kind::FLOAT:

			processor_write_word ( bytes, size, offset, in [ 0 ] );

			break;

		case processor_kind::VECTOR: {

			int32_t step = ( flags & PROCESSOR_COLUMN_OF_ROWS ) ? stride : 4;

			for ( int32_t i = 0; i < shape.rows; i++ )
				processor_write_word ( bytes, size, offset + static_cast < int64_t > ( i ) * step, in [ i ] );

			break;

		}

		case processor_kind::MATRIX:

			for ( int32_t c = 0; c < shape.columns; c++ )
				for ( int32_t r = 0; r < shape.rows; r++ )
					processor_write_word ( bytes, size, offset + ( ( flags & PROCESSOR_ROW_MAJOR ) ? static_cast < int64_t > ( r ) * stride + c * 4 : static_cast < int64_t > ( c ) * stride + r * 4 ), in [ c * shape.rows + r ] );

			break;

		case processor_kind::ARRAY: {

			int32_t each = processor_type_at ( module, shape.element ).words;

			for ( int32_t i = 0; i < shape.count; i++ )
				processor_write_laid ( module, shape.element, bytes, size, offset + static_cast < int64_t > ( i ) * shape.stride, matrix_stride, flags, in + i * each );

			break;

		}

		case processor_kind::STRUCTURE:

			for ( int32_t m = 0; m < shape.count; m++ ) {

				const processor_member& member = module.members [ shape.first_member + m ];

				processor_write_laid ( module, member.type, bytes, size, offset + member.offset, member.matrix_stride, member.row_major ? PROCESSOR_ROW_MAJOR : 0u, in + member.plain );

			}

			break;

		default:

			break;

	}

}

void shade::processor_fetch ( processor_run& run, processor_lane& lane, const uint32_t* pointer, uint32_t* out ) {

	const processor_module& module = *run.module;
	const processor_type& shape = processor_type_at ( module, pointer [ 2 ] );
	int32_t words = shape.words;

	if ( pointer [ 0 ] == PROCESSOR_SPACE_LANE ) {

		int64_t offset = static_cast < int64_t > ( static_cast < int32_t > ( pointer [ 1 ] ) );
		bool inside = offset >= 0 && offset + words <= lane.memory.count ( );

		for ( int32_t i = 0; i < words; i++ )
			out [ i ] = inside ? lane.memory [ static_cast < int32_t > ( offset ) + i ] : 0u;

		return;

	}

	int32_t variable = static_cast < int32_t > ( pointer [ 0 ] ) - 1;

	if ( variable >= 0 && variable < module.variables.count ( ) && module.variables [ variable ].storage == SPIRV_STORAGE_UNIFORM_CONSTANT ) {

		out [ 0 ] = static_cast < uint32_t > ( variable );
		out [ 1 ] = 0;
		out [ 2 ] = pointer [ 1 ];

		return;

	}

	uint8_t* bytes = nullptr;
	int64_t size = 0;
	bool writable = false;

	bool found = processor_space_bytes ( run, pointer [ 0 ], bytes, size, writable );
	int64_t from = static_cast < int32_t > ( pointer [ 1 ] );

	if ( found && pointer [ 4 ] == 0 && ( words == 1 || shape.kind == processor_kind::VECTOR ) && from >= 0 && from + words * 4 <= size ) {

		stock::bytes_copy ( out, bytes + from, words * 4 );

		return;

	}

	for ( int32_t i = 0; i < words; i++ )
		out [ i ] = 0;

	if ( found )
		processor_read_laid ( module, pointer [ 2 ], bytes, size, static_cast < int32_t > ( pointer [ 1 ] ), static_cast < int32_t > ( pointer [ 3 ] ), pointer [ 4 ], out );

}

void shade::processor_place ( processor_run& run, processor_lane& lane, const uint32_t* pointer, const uint32_t* in ) {

	const processor_module& module = *run.module;
	int32_t words = processor_type_at ( module, pointer [ 2 ] ).words;

	if ( pointer [ 0 ] == PROCESSOR_SPACE_LANE ) {

		int64_t offset = static_cast < int64_t > ( static_cast < int32_t > ( pointer [ 1 ] ) );

		if ( offset >= 0 && offset + words <= lane.memory.count ( ) )
			for ( int32_t i = 0; i < words; i++ )
				lane.memory [ static_cast < int32_t > ( offset ) + i ] = in [ i ];

		return;

	}

	uint8_t* bytes = nullptr;
	int64_t size = 0;
	bool writable = false;

	if ( processor_space_bytes ( run, pointer [ 0 ], bytes, size, writable ) && writable )
		processor_write_laid ( module, pointer [ 2 ], bytes, size, static_cast < int32_t > ( pointer [ 1 ] ), static_cast < int32_t > ( pointer [ 3 ] ), pointer [ 4 ], in );

}

void shade::processor_chain ( processor_run& run, processor_lane& lane, const uint32_t* base, const uint32_t* indices, int32_t count, uint32_t* out ) {

	const processor_module& module = *run.module;
	bool plain = base [ 0 ] == PROCESSOR_SPACE_LANE;
	uint32_t type = base [ 2 ];

	for ( int32_t i = 0; i < PROCESSOR_POINTER_WORDS; i++ )
		out [ i ] = base [ i ];

	for ( int32_t k = 0; k < count; k++ ) {

		const processor_type& shape = processor_type_at ( module, type );
		int32_t index = processor_whole ( run, lane, indices [ k ] );
		int32_t stride = out [ 3 ] > 0 ? static_cast < int32_t > ( out [ 3 ] ) : 16;

		switch ( shape.kind ) {

			case processor_kind::STRUCTURE: {

				if ( index < 0 || index >= shape.count ) {

					out [ 1 ] = 0x7FFFFFFFu;

					break;

				}

				const processor_member& member = module.members [ shape.first_member + index ];

				if ( plain ) {

					out [ 1 ] += static_cast < uint32_t > ( member.plain );

				} else {

					out [ 1 ] += static_cast < uint32_t > ( member.offset );
					out [ 3 ] = static_cast < uint32_t > ( member.matrix_stride );
					out [ 4 ] = member.row_major ? PROCESSOR_ROW_MAJOR : 0u;

				}

				type = member.type;

				break;

			}

			case processor_kind::ARRAY:
			case processor_kind::RUNTIME_ARRAY:

				if ( plain )
					out [ 1 ] += static_cast < uint32_t > ( index * processor_type_at ( module, shape.element ).words );
				else if ( processor_type_at ( module, shape.element ).kind == processor_kind::IMAGE )
					out [ 1 ] = static_cast < uint32_t > ( index );
				else
					out [ 1 ] += static_cast < uint32_t > ( index * shape.stride );

				type = shape.element;

				break;

			case processor_kind::MATRIX:

				if ( plain ) {

					out [ 1 ] += static_cast < uint32_t > ( index * shape.rows );

				} else if ( out [ 4 ] & PROCESSOR_ROW_MAJOR ) {

					out [ 1 ] += static_cast < uint32_t > ( index * 4 );
					out [ 4 ] = PROCESSOR_COLUMN_OF_ROWS;

				} else {

					out [ 1 ] += static_cast < uint32_t > ( index * stride );
					out [ 4 ] = 0;

				}

				type = shape.element;

				break;

			case processor_kind::VECTOR:

				if ( plain )
					out [ 1 ] += static_cast < uint32_t > ( index );
				else
					out [ 1 ] += static_cast < uint32_t > ( index * ( ( out [ 4 ] & PROCESSOR_COLUMN_OF_ROWS ) ? stride : 4 ) );

				out [ 4 ] = 0;
				type = shape.element;

				break;

			default:

				break;

		}

	}

	out [ 2 ] = type;

}

uint32_t shade::processor_array_length ( processor_run& run, const uint32_t* pointer, int32_t member ) {

	const processor_module& module = *run.module;
	const processor_type& block = processor_type_at ( module, pointer [ 2 ] );
	uint8_t* bytes = nullptr;
	int64_t size = 0;
	bool writable = false;

	if ( block.kind != processor_kind::STRUCTURE || member < 0 || member >= block.count || !processor_space_bytes ( run, pointer [ 0 ], bytes, size, writable ) )
		return 0;

	const processor_member& field = module.members [ block.first_member + member ];
	int32_t stride = processor_type_at ( module, field.type ).stride;
	int64_t room = size - static_cast < int64_t > ( pointer [ 1 ] ) - field.offset;

	return stride > 0 && room > 0 ? static_cast < uint32_t > ( room / stride ) : 0u;

}