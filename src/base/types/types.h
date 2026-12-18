#pragma once

typedef __INT8_TYPE__ int8_t;
typedef __INT16_TYPE__ int16_t;
typedef __INT32_TYPE__ int32_t;
typedef __INT64_TYPE__ int64_t;
typedef __UINT8_TYPE__ uint8_t;
typedef __UINT16_TYPE__ uint16_t;
typedef __UINT32_TYPE__ uint32_t;
typedef __UINT64_TYPE__ uint64_t;
typedef __SIZE_TYPE__ size_t;
typedef __INTPTR_TYPE__ intptr_t;
typedef __UINTPTR_TYPE__ uintptr_t;

#define LATHE_INT32_LEAST ( -2147483647 - 1 )
#define LATHE_INT32_MOST 2147483647
#define LATHE_INT64_LEAST ( -9223372036854775807ll - 1 )
#define LATHE_INT64_MOST 9223372036854775807ll
#define LATHE_UINT32_MOST 4294967295u
#define LATHE_UINT64_MOST 18446744073709551615ull