#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/strings/writer/writer.h"

#define JSON_DEPTH_MOST 256
#define JSON_NO_NODE -1

namespace stock {

	enum class json_kind : uint8_t {

		NOTHING,
		TRUTH,
		NUMBER,
		TEXT,
		LIST,
		OBJECT

	};

	struct json_options {

		bool comments = false;
		bool trailing_commas = false;
		int32_t depth_most = JSON_DEPTH_MOST;

	};

	struct json_node {

		json_kind kind = json_kind::NOTHING;
		bool truth = false;
		bool whole = false;
		double number = 0.0;
		int64_t integer = 0;
		int32_t text_from = 0;
		int32_t text_size = 0;
		int32_t key_from = 0;
		int32_t key_size = -1;
		int32_t first = JSON_NO_NODE;
		int32_t last = JSON_NO_NODE;
		int32_t next = JSON_NO_NODE;
		int32_t count = 0;

	};

	struct json_document {

		list < json_node > nodes;
		list < char > letters;
		text problem;
		int32_t line = 0;
		int32_t column = 0;

	};

	struct json_reader {

		const char* letters = nullptr;
		int32_t size = 0;
		int32_t at = 0;
		int32_t depth = 0;
		json_options options;
		json_document* into = nullptr;

	};

	struct json_level {

		bool object = false;
		int32_t count = 0;

	};

	struct json_writer {

		writer out;
		list < json_level > levels;
		bool pretty = false;
		int32_t indent = 2;
		bool after_key = false;

	};

	bool json_read ( const char* letters, int32_t size, json_document& out, const json_options& options = json_options ( ) );

	bool json_fail ( json_reader& reader, const char* why );

	bool json_skip ( json_reader& reader );

	bool json_value ( json_reader& reader, int32_t& made );

	bool json_word ( json_reader& reader, const char* word );

	bool json_string ( json_reader& reader, int32_t& from, int32_t& size );

	bool json_escape_read ( json_reader& reader, uint32_t& code );

	bool json_number ( json_reader& reader, json_node& node );

	bool json_container ( json_reader& reader, int32_t node, bool object );

	int32_t json_add ( json_document& document, json_kind kind );

	void json_append ( json_document& document, int32_t parent, int32_t child );

	const json_node* json_at ( const json_document& document, int32_t node );

	json_kind json_kind_of ( const json_document& document, int32_t node );

	int32_t json_member ( const json_document& document, int32_t object, const char* name );

	int32_t json_item ( const json_document& document, int32_t list_node, int32_t index );

	const char* json_text_of ( const json_document& document, int32_t node );

	const char* json_key_of ( const json_document& document, int32_t node );

	double json_number_of ( const json_document& document, int32_t node, double fallback );

	int64_t json_integer_of ( const json_document& document, int32_t node, int64_t fallback );

	bool json_truth_of ( const json_document& document, int32_t node, bool fallback );

	void json_escape ( writer& out, const char* value, int32_t size );

	void json_separate ( json_writer& to );

	void json_newline ( json_writer& to, int32_t depth );

	void json_begin_object ( json_writer& to );

	void json_begin_list ( json_writer& to );

	void json_end ( json_writer& to );

	void json_key ( json_writer& to, const char* name, int32_t size = -1 );

	void json_write_text ( json_writer& to, const char* value, int32_t size = -1 );

	void json_write_number ( json_writer& to, double value );

	void json_write_integer ( json_writer& to, int64_t value );

	void json_write_truth ( json_writer& to, bool value );

	void json_write_nothing ( json_writer& to );

	void json_write_node ( json_writer& to, const json_document& document, int32_t node );

}