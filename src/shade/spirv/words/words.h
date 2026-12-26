#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define SPIRV_MAGIC 0x07230203u
#define SPIRV_VERSION_1_5 0x00010500u
#define SPIRV_HEADER_WORDS 5
#define SPIRV_OP_EXTENSION 10u
#define SPIRV_OP_EXT_INST_IMPORT 11u
#define SPIRV_OP_EXT_INST 12u
#define SPIRV_OP_MEMORY_MODEL 14u
#define SPIRV_OP_ENTRY_POINT 15u
#define SPIRV_OP_EXECUTION_MODE 16u
#define SPIRV_OP_CAPABILITY 17u
#define SPIRV_OP_TYPE_VOID 19u
#define SPIRV_OP_TYPE_BOOL 20u
#define SPIRV_OP_TYPE_INT 21u
#define SPIRV_OP_TYPE_FLOAT 22u
#define SPIRV_OP_TYPE_VECTOR 23u
#define SPIRV_OP_TYPE_MATRIX 24u
#define SPIRV_OP_TYPE_IMAGE 25u
#define SPIRV_OP_TYPE_SAMPLER 26u
#define SPIRV_OP_TYPE_SAMPLED_IMAGE 27u
#define SPIRV_OP_TYPE_ARRAY 28u
#define SPIRV_OP_TYPE_RUNTIME_ARRAY 29u
#define SPIRV_OP_TYPE_STRUCT 30u
#define SPIRV_OP_TYPE_POINTER 32u
#define SPIRV_OP_TYPE_FUNCTION 33u
#define SPIRV_OP_CONSTANT 43u
#define SPIRV_OP_CONSTANT_COMPOSITE 44u
#define SPIRV_OP_CONSTANT_NULL 46u
#define SPIRV_OP_FUNCTION 54u
#define SPIRV_OP_FUNCTION_PARAMETER 55u
#define SPIRV_OP_FUNCTION_END 56u
#define SPIRV_OP_FUNCTION_CALL 57u
#define SPIRV_OP_VARIABLE 59u
#define SPIRV_OP_LOAD 61u
#define SPIRV_OP_STORE 62u
#define SPIRV_OP_ACCESS_CHAIN 65u
#define SPIRV_OP_ATOMIC_ADD 234u
#define SPIRV_OP_ATOMIC_MAX 239u
#define SPIRV_OP_ATOMIC_OR 241u
#define SPIRV_OP_DECORATE 71u
#define SPIRV_OP_MEMBER_DECORATE 72u
#define SPIRV_OP_COMPOSITE_CONSTRUCT 80u
#define SPIRV_OP_COMPOSITE_EXTRACT 81u
#define SPIRV_OP_RETURN 253u
#define SPIRV_OP_RETURN_VALUE 254u
#define SPIRV_OP_LABEL 248u
#define SPIRV_OP_DEMOTE 5380u
#define SPIRV_OP_TYPE_RAY_QUERY 4472u
#define SPIRV_OP_RAY_QUERY_BEGIN 4473u
#define SPIRV_OP_RAY_QUERY_PROCEED 4477u
#define SPIRV_OP_RAY_QUERY_KIND 4479u
#define SPIRV_OP_TYPE_RAY_SCENE 5341u
#define SPIRV_OP_RAY_QUERY_AWAY 6018u
#define SPIRV_OP_RAY_QUERY_ITEM 6020u
#define SPIRV_OP_RAY_QUERY_TRIANGLE 6023u
#define SPIRV_OP_RAY_QUERY_PLACE 6024u
#define SPIRV_CAPABILITY_SHADER 1u
#define SPIRV_CAPABILITY_DEMOTE 5379u
#define SPIRV_CAPABILITY_RAY_QUERY 4472u
#define SPIRV_RAY_SOLID 1u
#define SPIRV_RAY_FIRST 4u
#define SPIRV_GLSL_PACK_UNORM_2X16 57u
#define SPIRV_ADDRESSING_LOGICAL 0u
#define SPIRV_MEMORY_GLSL450 1u
#define SPIRV_MODEL_VERTEX 0u
#define SPIRV_MODEL_FRAGMENT 4u
#define SPIRV_MODEL_COMPUTE 5u
#define SPIRV_CAPABILITY_NON_UNIFORM 5301u
#define SPIRV_CAPABILITY_NON_UNIFORM_TEXTURES 5307u
#define SPIRV_MODE_ORIGIN_UPPER_LEFT 7u
#define SPIRV_MODE_LOCAL_SIZE 17u
#define SPIRV_DECORATION_BLOCK 2u
#define SPIRV_DECORATION_NON_UNIFORM 5300u
#define SPIRV_DECORATION_ARRAY_STRIDE 6u
#define SPIRV_DECORATION_BUILT_IN 11u
#define SPIRV_DECORATION_INVARIANT 18u
#define SPIRV_DECORATION_LOCATION 30u
#define SPIRV_DECORATION_BINDING 33u
#define SPIRV_DECORATION_SET 34u
#define SPIRV_DECORATION_OFFSET 35u
#define SPIRV_BUILT_IN_POSITION 0u
#define SPIRV_BUILT_IN_SAMPLE_MASK 20u
#define SPIRV_BUILT_IN_VERTEX_INDEX 42u
#define SPIRV_BUILT_IN_INSTANCE_INDEX 43u
#define SPIRV_STORAGE_UNIFORM_CONSTANT 0u
#define SPIRV_STORAGE_INPUT 1u
#define SPIRV_STORAGE_UNIFORM 2u
#define SPIRV_STORAGE_OUTPUT 3u
#define SPIRV_STORAGE_PRIVATE 6u
#define SPIRV_STORAGE_FUNCTION 7u
#define SPIRV_STORAGE_PUSH_CONSTANT 9u
#define SPIRV_STORAGE_STORAGE_BUFFER 12u
#define SPIRV_FUNCTION_NONE 0u

namespace shade {

	struct spirv_words {

		stock::list < uint32_t > words;
		uint32_t bound = 1;
		int32_t open = -1;

		uint32_t id ( );

		void begin ( uint32_t code );

		void put ( uint32_t word );

		void put_text ( const char* text );

		void end ( );

		template < typename... values >
		void op ( uint32_t code, values... operands ) {

			const uint32_t list [ sizeof... ( values ) + 1 ] = { static_cast < uint32_t > ( operands )..., 0u };

			begin ( code );

			for ( int32_t i = 0; i < static_cast < int32_t > ( sizeof... ( values ) ); i++ )
				put ( list [ i ] );

			end ( );

		}

		void module ( stock::list < uint32_t >& out ) const;

	};

	uint32_t spirv_float_bits ( float value );

}