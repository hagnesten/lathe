#pragma once
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

#define FILMING_USAGE "lathe film <from> [to.film] [--sound file] [--quality 80] [--size WxH] [--rate n] [--sharp] [--tiled] [--silent]"
#define FILMING_LOOK 200000000ll

namespace program {

	int32_t filming_run ( const stock::list < stock::text >& arguments );

	int32_t filming_fail ( const stock::text& why );

}