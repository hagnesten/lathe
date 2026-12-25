#pragma once

#include "workshop/shell/shell.h"
#include "code/compile/front/entities/entities.h"
#include "code/compile/front/reader/reader.h"
#include "code/compile/middle/ir/ir.h"
#include "code/compile/back/machine/machine.h"
#include "world/lines/lines.h"
#include "world/older/older.h"
#include "world/resources/resources.h"
#include "world/links/hierarchy/hierarchy.h"
#include "physics/soft/softness/softness.h"
#include "play/forming/forming.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/double_double/double_double.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/arena/arena.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "os/files/folders/folders.h"
#include "os/process/machine/machine.h"

#ifdef LATHE_TESTS
#include "tests/suite/suite.h"
#endif