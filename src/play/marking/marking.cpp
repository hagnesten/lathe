#include "play/marking/marking.h"
#include "stock/math/scalar/scalar.h"
#include "world/cells/cells.h"

uint32_t play::marking_number ( const world::world& in, world::entity one ) {

	lathe::mark_3d mark;

	return world::cells_read ( in, one, in.types.mark_3d, mark ) ? stock::min ( mark.number, static_cast < uint32_t > ( MESH_MARKS_MOST ) ) : 0u;

}