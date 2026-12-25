#include "tests/declarations_tests/declarations_tests.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

bool tests::declarations_read ( const char* letters, code::declared_unit& unit, code::problems& report ) {

	code::source_file file;

	code::source_read ( "game.cpp", letters, stock::length ( letters ), file, report );

	return code::declare_read ( file, unit, report );

}

const code::declared_member* tests::declarations_member ( const code::declaration& in, const char* name ) {

	for ( const code::declared_member& member : in.members )
		if ( member.name == name )
			return &member;

	return nullptr;

}

void tests::declarations_read_components_and_systems ( check& report ) {

	const char* source =
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::component]] mover {\n"
		"\tfloat speed = 4;\n"
		"\tint32_t lanes [ 2 * 3 ];\n"
		"\tfloat x, y = 2, z;\n"
		"\t[[lathe::range ( 0, 1 ), lathe::unit ( \"m\" )]] float grip = 0.5f;\n"
		"\tstatic constexpr int32_t most = 9;\n"
		"\tmover ( ) = default;\n"
		"\tvoid tweak ( int32_t by ) { speed += by; }\n"
		"};\n"
		"[[lathe::system ( tick, before ( spawn ), parallel )]]\n"
		"void move_things ( lathe::query < lathe::position&, const mover& > things, const lathe::input& input, const lathe::tick& now ) {\n"
		"\tfor ( auto [ at, how ] : things )\n"
		"\t\tat.value += input.move * how.speed * now.step;\n"
		"}\n"
		"void helper ( ) { }\n"
		"}\n";
	code::declared_unit unit;
	code::problems problems;

	report.expect ( declarations_read ( source, unit, problems ) && problems.errors == 0, "the design's own example reads without problems" );

	const code::declaration* mover = code::declare_find ( unit, "mover" );
	const code::declaration* system = code::declare_find ( unit, "move_things" );

	report.expect ( unit.declarations.count ( ) == 2 && mover && system && !code::declare_find ( unit, "helper" ), "a struct and the attributed function, not the plain one" );

	if ( !mover || !system )
		return;

	report.expect ( mover->space == "game" && code::declare_has_attribute ( mover->attributes, "component" ) && mover->has_functions && !mover->has_virtual, "the struct's namespace, attribute and member functions" );

	const code::declared_member* speed = declarations_member ( *mover, "speed" );
	const code::declared_member* lanes = declarations_member ( *mover, "lanes" );
	const code::declared_member* y = declarations_member ( *mover, "y" );
	const code::declared_member* grip = declarations_member ( *mover, "grip" );
	const code::declared_member* most = declarations_member ( *mover, "most" );

	report.expect ( speed && speed->has_default && speed->default_text == "4" && unit.types [ speed->type ].name == "float", "a member with its type and default" );
	report.expect ( lanes && lanes->count == 6, "array sizes are worked out" );
	report.expect ( y && y->default_text == "2" && declarations_member ( *mover, "x" ) && declarations_member ( *mover, "z" ), "several members in one declaration" );
	report.expect ( grip && grip->attributes.count ( ) == 2 && grip->attributes [ 0 ].arguments.count ( ) == 2 && grip->attributes [ 0 ].arguments [ 1 ].name == "1" && grip->attributes [ 1 ].arguments [ 0 ].name == "m", "member attributes with numbers and decoded text" );
	report.expect ( most && most->is_static && mover->members.count ( ) == 7, "static members are marked; constructors and functions are not members" );

	const code::declared_attribute* phase = code::declare_find_attribute ( system->attributes, "system" );

	report.expect ( phase && phase->arguments.count ( ) == 3 && phase->arguments [ 0 ].name == "tick" && phase->arguments [ 1 ].name == "before" && phase->arguments [ 1 ].values.count ( ) == 1 && phase->arguments [ 1 ].values [ 0 ] == "spawn" && phase->arguments [ 2 ].name == "parallel", "system options with their values" );
	report.expect ( system->parameters.count ( ) == 3 && system->parameters [ 0 ].name == "things" && system->parameters [ 2 ].name == "now", "the parameters, in order" );

	const code::type_ref& query = unit.types [ system->parameters [ 0 ].type ];

	report.expect ( query.name == "lathe::query" && query.arguments.count ( ) == 2, "a query with its two arguments" );
	report.expect ( unit.types [ query.arguments [ 0 ] ].name == "lathe::position" && unit.types [ query.arguments [ 0 ] ].is_reference && !unit.types [ query.arguments [ 0 ] ].is_const, "the first written" );
	report.expect ( unit.types [ query.arguments [ 1 ] ].name == "mover" && unit.types [ query.arguments [ 1 ] ].is_const && unit.types [ query.arguments [ 1 ] ].is_reference, "the second read" );
	report.expect ( unit.types [ system->parameters [ 1 ].type ].name == "lathe::input" && unit.types [ system->parameters [ 1 ].type ].is_const, "a resource read through a const reference" );

}

void tests::declarations_read_enums_nesting_and_templates ( check& report ) {

	const char* source =
		"namespace outer { namespace inner {\n"
		"enum class [[lathe::enum]] mood : uint8_t { calm, angry = 5, tired, worst = angry * 2 + 1 };\n"
		"struct [[lathe::component]] holder {\n"
		"\tstruct [[lathe::component]] part { int32_t a; };\n"
		"\tenum kind { one, two };\n"
		"public:\n"
		"\tlathe::buffer < lathe::entity > crowd;\n"
		"\tunsigned int count = 0;\n"
		"\tlathe::table < int32_t, lathe::list < float >> nested;\n"
		"};\n"
		"template < typename t > struct box { t value; };\n"
		"} }\n"
		"#if 0\n"
		"struct [[lathe::component]] hidden { int x; };\n"
		"#endif\n"
		"struct virtual_one : base < int > { virtual void f ( ); int left; };\n";
	code::declared_unit unit;
	code::problems problems;

	report.expect ( declarations_read ( source, unit, problems ), "nested code reads without problems" );

	const code::declaration* mood = code::declare_find ( unit, "mood" );

	report.expect ( mood && mood->kind == code::declared_kind::ENUM && mood->space == "outer::inner" && mood->underlying == "uint8_t", "an enum with its namespace and base" );
	report.expect ( mood && mood->values.count ( ) == 4 && mood->values [ 0 ].value == 0 && mood->values [ 1 ].value == 5 && mood->values [ 2 ].value == 6 && mood->values [ 3 ].value == 11, "enumerator values counted on and worked out from earlier ones" );

	const code::declaration* holder = code::declare_find ( unit, "holder" );

	report.expect ( code::declare_find ( unit, "holder::part" ) && code::declare_find ( unit, "holder::kind" ), "nested structs and enums keep their outer name" );

	if ( holder ) {

		const code::declared_member* crowd = declarations_member ( *holder, "crowd" );
		const code::declared_member* count = declarations_member ( *holder, "count" );
		const code::declared_member* nested = declarations_member ( *holder, "nested" );

		report.expect ( crowd && unit.types [ crowd->type ].name == "lathe::buffer" && unit.types [ unit.types [ crowd->type ].arguments [ 0 ] ].name == "lathe::entity", "a template member with its argument" );
		report.expect ( count && unit.types [ count->type ].name == "unsigned int", "words of a basic type join" );
		report.expect ( nested && unit.types [ nested->type ].arguments.count ( ) == 2 && unit.types [ unit.types [ unit.types [ nested->type ].arguments [ 1 ] ].arguments [ 0 ] ].name == "float", ">> closes two template lists" );
		report.same ( holder->members.count ( ), 3, "and the holder has its three members" );

	}

	report.expect ( !code::declare_find ( unit, "box" ) && !code::declare_find ( unit, "hidden" ), "templates and branches not taken are left out" );

	const code::declaration* virtual_one = code::declare_find ( unit, "virtual_one" );

	report.expect ( virtual_one && virtual_one->has_bases && virtual_one->has_virtual && declarations_member ( *virtual_one, "left" ), "bases and virtual functions are noted" );

}

void tests::declarations_keep_methods_and_templates_when_asked ( check& report ) {

	const char* source =
		"namespace game {\n"
		"struct bag {\n"
		"\tint32_t count = 0;\n"
		"\tbool has ( int32_t what, float least = 0.5f ) const { return count > what; }\n"
		"};\n"
		"template < typename kind > struct shelf {\n"
		"\tkind* first = nullptr;\n"
		"\tint32_t size ( ) const { return 0; }\n"
		"};\n"
		"}\n";
	code::source_file file;
	code::declared_unit plain;
	code::declared_unit whole;
	code::problems problems;

	whole.every_function = true;
	whole.every_template = true;
	report.expect ( declarations_read ( source, plain, problems ) && plain.methods.empty ( ) && !code::declare_find ( plain, "shelf" ), "methods and templates are left out as usual" );
	report.expect ( code::source_read ( "game.cpp", source, stock::length ( source ), file, problems ) && code::declare_read ( file, whole, problems ), "the same code reads with everything asked for" );
	report.same ( whole.methods.count ( ), 2, "both methods are kept" );

	if ( whole.methods.count ( ) == 2 ) {

		const code::declaration& has = whole.methods [ 0 ];

		report.expect ( has.name == "has" && has.space == "bag" && has.parameters.count ( ) == 2 && has.parameters [ 1 ].name == "least", "with the struct they belong to and their parameters" );
		report.expect ( whole.methods [ 1 ].name == "size" && whole.methods [ 1 ].space == "shelf", "those of a template too" );

	}

	const code::declaration* shelf = code::declare_find ( whole, "shelf" );

	report.expect ( shelf && declarations_member ( *shelf, "first" ), "and a template keeps its members" );

}

void tests::declarations_report_what_they_cannot_read ( check& report ) {

	code::declared_unit unit;
	code::problems problems;

	report.expect ( !declarations_read ( "struct [[lathe::component]] sized { int32_t slots [ count ]; };", unit, problems ) && problems.has ( "array size" ), "an array size that is not a constant" );
	problems.clear ( );
	report.expect ( !declarations_read ( "struct [[lathe::component]] open { int32_t a;", unit, problems ) && problems.has ( "never closed" ), "a struct never closed" );
	problems.clear ( );
	report.expect ( !declarations_read ( "struct [[lathe::component open { };", unit, problems ) && problems.count ( ) > 0, "an attribute list never closed" );
	problems.clear ( );
	report.expect ( !declarations_read ( "enum [[lathe::enum]] bad { a = b + 1 };", unit, problems ) && problems.has ( "enumerator" ), "an enumerator value that cannot be worked out" );

	const code::problem& first = problems.items [ 0 ];

	report.expect ( first.file == "game.cpp" && first.line == 1 && first.column > 1, "problems say where" );

}

void tests::declarations_survive_any_tokens ( check& report ) {

	const char* pieces [ 24 ] = { "struct", "enum", "class", "namespace", "template", "[[", "]]", "lathe::component", "(", ")", "{", "}", "<", ">", ">>", ";", ",", "int", "x", "=", "[", "]", "::", "1" };
	stock::random_state random = stock::random_seeded ( 404 );
	bool fine = true;

	for ( int32_t round = 0; round < 2000 && fine; round++ ) {

		stock::writer text;
		int32_t length = static_cast < int32_t > ( stock::random_below ( random, 60 ) );

		for ( int32_t i = 0; i < length; i++ )
			text.add ( pieces [ stock::random_below ( random, 24 ) ] ).letter ( ' ' );

		code::declared_unit unit;
		code::problems problems;

		declarations_read ( text.get ( ), unit, problems );

		for ( const code::declaration& one : unit.declarations )
			for ( const code::declared_member& member : one.members )
				fine = fine && member.type >= 0 && member.type < unit.types.count ( ) && member.count >= 1;

	}

	report.expect ( fine, "random token soup always ends, and what it reads is consistent" );

}

void tests::declarations_tests ( suite& into ) {

	into.add ( "declarations_read_components_and_systems", declarations_read_components_and_systems );
	into.add ( "declarations_read_enums_nesting_and_templates", declarations_read_enums_nesting_and_templates );
	into.add ( "declarations_keep_methods_and_templates_when_asked", declarations_keep_methods_and_templates_when_asked );
	into.add ( "declarations_report_what_they_cannot_read", declarations_report_what_they_cannot_read );
	into.add ( "declarations_survive_any_tokens", declarations_survive_any_tokens );

}