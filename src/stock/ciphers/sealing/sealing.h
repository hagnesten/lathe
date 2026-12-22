#pragma once

#include "stock/essentials/integers/integers.h"

#define SEALING_KEY_BYTES 32
#define SEALING_NONCE_BYTES 12
#define SEALING_TAG_BYTES 16

namespace stock {

	void sealing_tag ( const uint8_t* key, const uint8_t* nonce, const uint8_t* seen, int64_t seen_size, const uint8_t* hidden, int64_t size, uint8_t* tag );

	void sealing_close ( const uint8_t* key, const uint8_t* nonce, const uint8_t* seen, int64_t seen_size, uint8_t* bytes, int64_t size, uint8_t* tag );

	bool sealing_open ( const uint8_t* key, const uint8_t* nonce, const uint8_t* seen, int64_t seen_size, uint8_t* bytes, int64_t size, const uint8_t* tag );

	bool sealing_same ( const uint8_t* a, const uint8_t* b, int32_t size );

	void sealing_nonce ( uint64_t number, uint8_t* out );

}