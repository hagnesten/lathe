#include "workshop/lampwork/lampwork.h"
#include "graphics/shines/shines.h"
#include "os/files/files/files.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "workshop/browsing/browsing.h"
#include "workshop/journal/journal.h"
#include "workshop/making/making.h"
#include "world/cells/cells.h"
#include "sdk/lathe/lathe.h"

constinit const char* const workshop::lampwork_starter =
	"float3 shine ( float3 light, light_place at ) {\n"
	"\treturn light;\n"
	"}\n"
	"\n"
	"float3 shadow ( float3 light, float open, light_place at ) {\n"
	"\treturn light * open;\n"
	"}\n";

void workshop::lampwork_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "light_code",
			.title = "Write light code",
			.description = "Writes a new .shade file with a shine and a shadow function that change nothing yet, and has a 2D light use it. It is one step; undoing it leaves the file.",
			.keywords = "2d light shader falloff shadow shine shade code file new",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = lampwork_code,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the 2D light, as @id", .required = true },
				{ .name = "path", .tip = "The .shade file to write in the game's folder; shaders/light.shade, or the next free number, when left out" }
			}
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::lampwork_code ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* asked = given.get ( "path" );
	stock::text path ( asked ? asked : "" );
	stock::text relative;
	stock::text full;
	lathe::light_2d lamp;

	if ( !one.valid ( ) || !world::cells_read ( *at.doc->in, one, at.doc->in->types.light_2d, lamp ) || lamp.kind == lathe::LIGHT_2D_GLOBAL ) {

		out.message = stock::text ( one.valid ( ) ? "only a 2D light that shines from somewhere has code; the entity has none" : "there is no entity with that id in the document" );

		return false;

	}

	if ( path.empty ( ) )
		path = stock::text ( LAMPWORK_USUAL LAMPWORK_ENDING );

	for ( int32_t n = 2; !( asked && asked [ 0 ] ) && os::file_exists ( browsing_place ( *at.game, path ) ); n++ )
		path = stock::writer ( ).add ( LAMPWORK_USUAL ).number ( n ).add ( LAMPWORK_ENDING ).take ( );

	return making_file ( at, path.get ( ), LAMPWORK_ENDING, lampwork_starter, relative, full, out ) && journal_set ( *at.doc, id, "light_2d.code", actions_quoted ( relative ).get ( ) );

}

uint64_t workshop::lampwork_stamp ( const stock::list < stock::text >& files ) {

	uint64_t stamp = 1;

	for ( const stock::text& file : files ) {

		int64_t written = 0;

		os::file_modified ( file, written );
		stamp = stock::hash_bytes ( &written, sizeof ( written ), stamp );

	}

	return stamp;

}

const stock::text& workshop::lampwork_problem ( lamp_check& kept, const stock::text& root, const char* path ) {

	if ( kept.path == path && kept.root == root && kept.stamp == lampwork_stamp ( kept.files ) )
		return kept.problem;

	graphics::shine_program read;

	kept.root = root;
	kept.path = stock::text ( path );
	graphics::shines_compile ( root, kept.path, read );
	kept.files = stock::move ( read.read.files );
	kept.problem = stock::move ( read.read.problem );
	kept.stamp = lampwork_stamp ( kept.files );

	return kept.problem;

}