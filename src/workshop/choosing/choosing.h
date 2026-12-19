#pragma once

#include "stock/essentials/integers/integers.h"
#include "workshop/shell/shell.h"

namespace workshop {

	void choosing_settle ( shell& made );

	bool choosing_has ( const shell& made, uint64_t id );

	void choosing_only ( shell& made, uint64_t id );

	void choosing_toggle ( shell& made, uint64_t id );

	void choosing_add ( shell& made, uint64_t id );

	void choosing_range ( shell& made, uint64_t to );

	void choosing_click ( shell& made, uint64_t id, bool control, bool shift );

	void choosing_adopt ( shell& made, const stock::list < uint64_t >& ids );

}