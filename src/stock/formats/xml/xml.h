#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define XML_DEPTH_MOST 256
#define XML_NO_NODE -1

namespace stock {

	enum class xml_kind : uint8_t {

		ELEMENT,
		TEXT

	};

	struct xml_options {

		bool keep_blank_text = false;
		int32_t depth_most = XML_DEPTH_MOST;

	};

	struct xml_node {

		xml_kind kind = xml_kind::ELEMENT;
		int32_t name_from = 0;
		int32_t name_size = 0;
		int32_t text_from = 0;
		int32_t text_size = 0;
		int32_t attributes_first = 0;
		int32_t attributes_count = 0;
		int32_t parent = XML_NO_NODE;
		int32_t first = XML_NO_NODE;
		int32_t last = XML_NO_NODE;
		int32_t next = XML_NO_NODE;
		int32_t count = 0;
		int32_t line = 0;

	};

	struct xml_attribute {

		int32_t name_from = 0;
		int32_t name_size = 0;
		int32_t value_from = 0;
		int32_t value_size = 0;

	};

	struct xml_document {

		list < xml_node > nodes;
		list < xml_attribute > attributes;
		list < char > letters;
		text problem;
		int32_t line = 0;
		int32_t column = 0;

	};

	struct xml_reader {

		const char* letters = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		int32_t depth = 0;
		int32_t counted = 0;
		int32_t lines = 1;
		xml_options options;
		xml_document* into = nullptr;

	};

	struct xml_level {

		text name;
		bool children = false;
		bool texted = false;

	};

	struct xml_writer {

		writer out;
		list < xml_level > levels;
		bool tag_open = false;
		bool pretty = false;
		int32_t indent = 2;

	};

	bool xml_read ( const char* letters, int32_t size, xml_document& out, const xml_options& options = xml_options ( ) );

	bool xml_fail ( xml_reader& reader, const char* why );

	bool xml_starts ( const xml_reader& reader, const char* head );

	bool xml_blank ( char letter );

	void xml_skip_blank ( xml_reader& reader );

	bool xml_char ( uint32_t code );

	bool xml_name_start ( uint32_t code );

	bool xml_name_letter ( uint32_t code );

	bool xml_code ( xml_reader& reader, uint32_t& code, int32_t& used );

	bool xml_name ( xml_reader& reader, int32_t& from, int32_t& size );

	bool xml_misc ( xml_reader& reader, bool& found );

	bool xml_doctype ( xml_reader& reader );

	bool xml_reference ( xml_reader& reader );

	bool xml_attribute_value ( xml_reader& reader, int32_t& from, int32_t& size );

	bool xml_element ( xml_reader& reader, int32_t parent, int32_t& made );

	bool xml_content ( xml_reader& reader, int32_t element );

	void xml_keep_text ( xml_reader& reader, int32_t element, int32_t from );

	int32_t xml_add ( xml_document& document, xml_kind kind, int32_t parent );

	bool xml_same ( const xml_document& document, int32_t from, int32_t size, const char* name );

	const char* xml_name_of ( const xml_document& document, int32_t node );

	const char* xml_text_of ( const xml_document& document, int32_t node );

	const char* xml_attribute_of ( const xml_document& document, int32_t node, const char* name );

	int32_t xml_child ( const xml_document& document, int32_t node, const char* name );

	int32_t xml_next_named ( const xml_document& document, int32_t node );

	void xml_inner_text ( const xml_document& document, int32_t node, writer& out );

	void xml_escape ( writer& out, const char* value, int32_t size, bool attribute );

	void xml_declaration ( xml_writer& to );

	void xml_begin ( xml_writer& to, const char* name );

	void xml_write_attribute ( xml_writer& to, const char* name, const char* value );

	void xml_write_text ( xml_writer& to, const char* value, int32_t size = -1 );

	void xml_end ( xml_writer& to );

}