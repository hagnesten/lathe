#pragma once

#include "code/compile/back/registers/ranges/ranges.h"
#include "stock/strings/writer/writer.h"

#define ROUNDS_MOST 12
#define ROUNDS_JOINED 4

namespace code {

	bool rounds_run ( machine_function& into, bool brief, stock::writer& why );

}