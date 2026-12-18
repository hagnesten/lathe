#pragma once

#include "stock/essentials/integers/integers.h"
#include "fonts/file/view/view.h"

#define KERN_TABLES_MOST 64
#define KERN_HORIZONTAL 0x01
#define KERN_MINIMUM 0x02
#define KERN_CROSS 0x04
#define KERN_OVERRIDE 0x08
#define KERN_APPLE_VERTICAL 0x80
#define KERN_APPLE_CROSS 0x40
#define KERN_APPLE_VARIATION 0x20

namespace fonts {

	int32_t kern_pair ( const view& pairs, int64_t count, uint32_t left, uint32_t right, bool& found );

	int32_t kern_value ( const view& table, uint32_t left, uint32_t right );

}