#include "graphics/shines/shines.h"
#include "graphics/beams/beams.h"
#include "graphics/shaders/shaders.h"
#include "shade/parser/parser.h"
#include "stock/strings/writer/writer.h"

constinit const char* const graphics::shines_place_source =
	"struct light_place {\n"
	"\tfloat2 world;\n"
	"\tfloat2 center;\n"
	"\tfloat2 off;\n"
	"\tfloat far;\n"
	"\tfloat reach;\n"
	"\tfloat share;\n"
	"\tfloat cone;\n"
	"\tfloat2 uv;\n"
	"\tfloat3 color;\n"
	"\tfloat time;\n"
	"\tfloat4 own;\n"
	"}\n"
	"\n";

constinit const char* const graphics::shines_fall_source =
	"float3 shine ( float3 light, light_place at ) {\n"
	"\treturn light;\n"
	"}\n"
	"\n";

constinit const char* const graphics::shines_shade_source =
	"float3 shadow ( float3 light, float open, light_place at ) {\n"
	"\treturn light * open;\n"
	"}\n"
	"\n";

bool graphics::shines_read ( void* context, const char* name, const char* from, stock::text& path, stock::text& source ) {

	shine_program& into = *static_cast < shine_program* > ( context );

	path = stock::text ( name );

	if ( path == SHINES_PLACE ) {

		source = stock::text ( shines_place_source );

		return true;

	}

	if ( path == SHINES_REST ) {

		stock::writer rest;

		if ( ( into.has & SHINES_FALLS ) == 0 )
			rest.add ( shines_fall_source );

		if ( ( into.has & SHINES_SHADES ) == 0 )
			rest.add ( shines_shade_source );

		source = rest.take ( );

		return true;

	}

	if ( !paints_file_read ( into.read, path, source ) )
		return false;

	into.has |= shines_functions ( source );

	return true;

}

uint32_t graphics::shines_functions ( const stock::text& source ) {

	shade::store memory;
	shade::problems report;
	shade::source whole;
	stock::list < shade::source > files;
	stock::list < shade::error > errors;
	uint32_t has = 0;

	whole.letters = source.get ( );
	whole.size = source.size ( );
	files.push ( whole );
	report.into = &errors;
	report.files = &files;

	for ( const shade::node* top = shade::parse ( whole.letters, whole.size, 0, memory, report ); top; top = top->next ) {

		if ( top->kind != shade::node_kind::FUNCTION )
			continue;

		has |= shade::slice_is ( top->name, "shine" ) ? SHINES_FALLS : 0u;
		has |= shade::slice_is ( top->name, "shadow" ) ? SHINES_SHADES : 0u;

	}

	return has;

}

bool graphics::shines_compile ( const stock::text& root, const stock::text& code, shine_program& out ) {

	stock::writer source;
	shade::request asked;

	out = shine_program ( );
	out.read.root = root;
	out.read.asked.code = code;

	if ( !code.ends ( ".shade" ) ) {

		out.read.problem = stock::writer ( ).add ( code ).add ( " is not a .shade file, and light code cannot be a graph" ).take ( );

		return false;

	}

	source.add ( "import \"" SHINES_PLACE "\";\nimport \"" ).add ( code ).add ( "\";\nimport \"" SHINES_REST "\";\n" ).add ( beam_source );
	asked.file = "built-in.shade";
	asked.source = source.get ( );
	asked.entry = "beam_pixel";
	asked.reader = shines_read;
	asked.reader_context = &out;

	if ( !shade::compile ( asked, out.read.made ) ) {

		const shade::error& first = out.read.made.errors [ 0 ];

		if ( first.file == asked.file )
			out.read.problem = stock::writer ( ).add ( code ).add ( ": " ).add ( first.message ).take ( );
		else
			out.read.problem = stock::writer ( ).add ( first.file ).add ( ", line " ).number ( first.line ).add ( ": " ).add ( first.message ).take ( );

		return false;

	}

	if ( out.has == 0 ) {

		out.read.problem = stock::writer ( ).add ( code ).add ( " has neither a shine nor a shadow function" ).take ( );

		return false;

	}

	for ( const shade::resource& one : out.read.made.reflect.resources ) {

		if ( one.name.starts ( "beam_" ) )
			continue;

		out.read.problem = stock::writer ( ).add ( code ).add ( ": " ).add ( one.name ).add ( " cannot be set on a light; read the four numbers of at.own and light_picture instead" ).take ( );

		return false;

	}

	return true;

}

void graphics::shines_fill ( shine_shelf& shelf, shine_code& made ) {

	shine_program program;
	gpu::pipeline_desc desc = shelf.plain;
	bool fine = shines_compile ( shelf.root, made.path, program );

	made.files = stock::move ( program.read.files );
	made.problem = stock::move ( program.read.problem );

	if ( !fine )
		return;

	desc.pixel = shaders_make ( shelf.on, program.read.made );

	gpu::pipeline pipeline = desc.pixel.value ? gpu::pipeline_make ( shelf.on, desc ) : gpu::pipeline ( );

	if ( !pipeline.value ) {

		made.problem = stock::writer ( ).add ( made.path ).add ( " could not be made on this graphics card" ).take ( );
		gpu::shader_destroy ( shelf.on, desc.pixel );

		return;

	}

	shines_drop ( shelf, made );
	made.pixel = desc.pixel;
	made.pipeline = pipeline;

}

int32_t graphics::shines_find ( shine_shelf& shelf, const char* path ) {

	if ( !path || !path [ 0 ] )
		return SHINES_NONE;

	for ( int32_t i = 0; i < shelf.codes.count ( ); i++ )
		if ( shelf.codes [ i ].path == path )
			return i;

	if ( shelf.codes.count ( ) >= SHINES_MOST )
		return SHINES_NONE;

	shine_code made;

	made.path = stock::text ( path );
	shines_fill ( shelf, made );
	shelf.codes.push ( stock::move ( made ) );

	return shelf.codes.count ( ) - 1;

}

int32_t graphics::shines_reload ( shine_shelf& shelf, const stock::text& path ) {

	int32_t done = 0;

	for ( shine_code& one : shelf.codes ) {

		if ( one.files.find ( path ) < 0 )
			continue;

		shines_fill ( shelf, one );
		done++;

	}

	return done;

}

gpu::pipeline graphics::shines_pipeline ( const shine_shelf& shelf, int32_t code ) {

	return code >= 0 && code < shelf.codes.count ( ) ? shelf.codes [ code ].pipeline : gpu::pipeline ( );

}

void graphics::shines_drop ( shine_shelf& shelf, shine_code& from ) {

	gpu::pipeline_destroy ( shelf.on, from.pipeline );
	gpu::shader_destroy ( shelf.on, from.pixel );
	from.pipeline = gpu::pipeline ( );
	from.pixel = gpu::shader ( );

}

void graphics::shines_end ( shine_shelf& shelf ) {

	for ( shine_code& one : shelf.codes )
		shines_drop ( shelf, one );

	shelf = shine_shelf ( );

}