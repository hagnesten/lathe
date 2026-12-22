#include "tests/shell_tools/shell_tools.h"
#include "fonts/builtin/pixel/pixel.h"
#include "stock/strings/writer/writer.h"

void tests::shell_bench_start ( shell_bench& bench ) {

	journal_bench_start ( bench );
	workshop::actions_builtin ( bench.registry );
	bench.at.doc = &bench.doc;
	fonts::pixel_font_open ( bench.bytes, bench.font );

}

void tests::shell_bench_open ( shell_bench& bench ) {

	workshop::shell_start ( bench.made, &bench.doc, bench.registry, bench.at, &bench.font, true );

}

const gui::node* tests::shell_node ( const workshop::shell& made, gui::node_kind kind, const char* words ) {

	for ( const gui::node& one : made.ui.nodes )
		if ( one.kind == kind && ( !words || one.words.find ( words ) >= 0 ) )
			return &one;

	return nullptr;

}

bool tests::shell_take ( check& report, const gui::node* found, const char* words, gui::node& out ) {

	if ( !found )
		return report.expect ( false, stock::writer ( ).add ( "the editor shows " ).add ( words ).get ( ) );

	out = *found;

	return true;

}