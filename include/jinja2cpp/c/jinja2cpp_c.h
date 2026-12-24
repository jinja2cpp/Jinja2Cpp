/*
 * The stable C API of Jinja2C++ (docs/api-2.0.md, 3.11).
 *
 * It is a library of its own, libjinja2cpp_c.so.1 (jinja2cpp::c in CMake, jinja2cpp-c in
 * pkg-config), whose binary interface does not follow the C++ library's: within ABI version 1
 * functions, constants and settings are only added. Strict C89: opaque handles, pointers and
 * int-sized constants, no struct layouts.
 *
 * Strings
 *   Text is UTF-8. A source, a JSON document or an output is a pointer with its length in bytes and
 *   may hold NUL characters; a name is NUL-terminated, and so are an error's strings, which a NUL
 *   character of the template or its data therefore ends early.
 *
 * Errors
 *   A function that can fail returns a j2_status. One with a `j2_error **err` parameter sets *err to
 *   NULL first and, when it fails, to a new error that the caller frees with j2_error_free; `err` may
 *   be NULL. J2_ENOMEM leaves *err NULL. An out parameter is NULL (or 0) after a failure.
 *   An error's text may quote the template and its data: escape it before showing it in HTML.
 *
 * Threads
 *   Configure an environment first (its settings, directories and loaders), on one thread. After that any number
 *   of threads may load templates from it and render, the same template included. Freeing a handle
 *   must not run at the same time as another call that is given that handle.
 *   A thread that loads or renders needs a stack of 128 KiB or more, and of 256 KiB or more when the library was built
 *   without optimisation or with a sanitizer. A larger one allows deeper recursion and data: what does not fit fails
 *   with an error.
 */
#ifndef JINJA2CPP_C_JINJA2CPP_C_H
#define JINJA2CPP_C_JINJA2CPP_C_H

#include <stddef.h>

#ifndef J2_API
#if defined(_WIN32)
#ifdef J2_BUILDING_LIBRARY
#define J2_API __declspec(dllexport)
#else
#define J2_API __declspec(dllimport)
#endif
#elif defined(__GNUC__)
#define J2_API __attribute__((visibility("default")))
#else
#define J2_API
#endif
#endif

#ifdef __cplusplus
extern "C"
{
#endif

/* The ABI version of this header; j2_abi_version returns the library's */
#define J2_ABI_VERSION 1

/* What a call returned. More values may be added: treat an unknown one as J2_ERROR */
typedef int j2_status;
enum
{
    J2_OK = 0,
    /* A template or its data failed: see the error */
    J2_ERROR = 1,
    /* Out of memory */
    J2_ENOMEM = 2,
    /* The host made a wrong call: a required argument is NULL, a value is not one the function knows */
    J2_EINVAL = 3
};

/* The settings an environment starts with */
enum
{
    /* Jinja2's defaults, for templates the host trusts: no autoescape, no limits but the nesting ones */
    J2_PRESET_DEFAULT = 0,
    /* For templates the host's users write: autoescape on, and bounds on a render's range(), sequences,
       output, steps and memory (jinja2::UntrustedSettings). It has no time limit: see "maxRenderTime". The
       host bounds what it passes in: the length of a source (or see "maxTemplateSize") and of a JSON
       document, whose memory does not count towards "maxRenderMemory" */
    J2_PRESET_UNTRUSTED = 1
};

/* What j2_error_code returns: the values of jinja2::ErrorCode (jinja2cpp/error_info.h describes each).
   A value never changes and more may be added, so accept unknown ones */
enum
{
    J2_CODE_UNSPECIFIED = 0,
    J2_CODE_UNEXPECTED_EXCEPTION = 1,
    J2_CODE_YET_UNSUPPORTED = 2,
    J2_CODE_FILE_NOT_FOUND = 3,
    J2_CODE_EXTENSION_DISABLED = 4,
    J2_CODE_TEMPLATE_ENV_ABSENT = 5,
    J2_CODE_TEMPLATE_NOT_FOUND = 6,
    J2_CODE_TEMPLATE_NOT_PARSED = 7,
    J2_CODE_INVALID_VALUE_TYPE = 8,
    J2_CODE_INVALID_TEMPLATE_NAME = 9,
    J2_CODE_METADATA_PARSE_ERROR = 10,
    J2_CODE_UNDEFINED_ERROR = 11,
    J2_CODE_RECURSION_LIMIT_EXCEEDED = 12,
    J2_CODE_UNKNOWN_FILTER = 13,
    J2_CODE_UNKNOWN_TEST = 14,
    J2_CODE_USER_CALLABLE_EXCEPTION = 15,
    J2_CODE_INTEGER_OUT_OF_RANGE = 16,
    J2_CODE_TEMPLATE_RUNTIME_ERROR = 17,
    J2_CODE_RESOURCE_LIMIT_EXCEEDED = 18,
    J2_CODE_TEMPLATE_EXPIRED = 19,
    J2_CODE_DATA_READ_ERROR = 20,
    J2_CODE_SECURITY_ERROR = 21,
    J2_CODE_EXPECTED_STRING_LITERAL = 1001,
    J2_CODE_EXPECTED_IDENTIFIER = 1002,
    J2_CODE_EXPECTED_SQUARE_BRACKET = 1003,
    J2_CODE_EXPECTED_ROUND_BRACKET = 1004,
    J2_CODE_EXPECTED_CURLY_BRACKET = 1005,
    J2_CODE_EXPECTED_TOKEN = 1006,
    J2_CODE_EXPECTED_EXPRESSION = 1007,
    J2_CODE_EXPECTED_END_OF_STATEMENT = 1008,
    J2_CODE_EXPECTED_RAW_END = 1009,
    J2_CODE_EXPECTED_META_END = 1010,
    J2_CODE_UNEXPECTED_TOKEN = 1011,
    J2_CODE_UNEXPECTED_STATEMENT = 1012,
    J2_CODE_UNEXPECTED_COMMENT_BEGIN = 1013,
    J2_CODE_UNEXPECTED_COMMENT_END = 1014,
    J2_CODE_UNEXPECTED_EXPR_BEGIN = 1015,
    J2_CODE_UNEXPECTED_EXPR_END = 1016,
    J2_CODE_UNEXPECTED_STMT_BEGIN = 1017,
    J2_CODE_UNEXPECTED_STMT_END = 1018,
    J2_CODE_UNEXPECTED_RAW_BEGIN = 1019,
    J2_CODE_UNEXPECTED_RAW_END = 1020,
    J2_CODE_UNEXPECTED_META_BEGIN = 1021,
    J2_CODE_UNEXPECTED_META_END = 1022,
    J2_CODE_TEMPLATE_SYNTAX_ERROR = 1023,
    J2_CODE_TEMPLATE_ASSERTION_ERROR = 1024
};

typedef struct j2_env j2_env;
typedef struct j2_template j2_template;
typedef struct j2_error j2_error;
typedef struct j2_source j2_source;
typedef struct j2_result j2_result;

/* The J2_ABI_VERSION the library was built with */
J2_API unsigned int j2_abi_version(void);
/* The version of Jinja2C++, such as "2.0.0"; static */
J2_API const char* j2_version_string(void);

/* ---- Environment ---- */

/* Makes an environment with one of the J2_PRESET_* settings. There is no default on purpose: whether the
   templates are trusted is the host's decision */
J2_API j2_status j2_env_new(int preset, j2_env** out);
/* Templates made with the environment stay valid and keep what they need of it. NULL is ignored */
J2_API void j2_env_free(j2_env* env);

/*
 * Changes settings of the templates made from now on. `json` is one object; a key it does not name
 * keeps its value, and when the call fails nothing changes. The keys are the members of
 * jinja2::Settings (jinja2cpp/template_env.h describes each):
 *
 *   true or false:  trimBlocks, lstripBlocks, keepTrailingNewline, autoReload, autoescape,
 *                   immutableContainers
 *   a string:       newlineSequence, variableStartString, variableEndString, blockStartString,
 *                   blockEndString, commentStartString, commentEndString, lineStatementPrefix,
 *                   lineCommentPrefix
 *   an integer:     cacheSize
 *   undefinedPolicy:    "default", "strict", "chainable" or "debug"
 *   templateLookup:     "oncePerRender" or "everyUse"
 *   autoescapeSelector: null, or {"enabledExtensions": ["html", "htm", "xml"], "disabledExtensions": [],
 *                       "defaultForString": true, "defaultValue": false}, these being the defaults;
 *                       it chooses by the template's name and wins over autoescape
 *   extensions:     {"doStatement", "loopControls", "i18n", "i18nNewstyle", "i18nTrimmed": true or false}
 *   limits:         {"maxRange", "maxSequenceSize", "maxOutputSize", "maxTemplateSize", "maxTemplateLoads",
 *                   "maxRenderSteps", "maxRenderTime" (milliseconds), "maxRenderDepth",
 *                   "maxExpressionDepth", "maxExpressionOperators", "maxBlockNesting", "maxRenderMemory":
 *                   an integer from 0 to 2^63 - 1, or 2^32 - 1 for
 *                   the depth, operator and nesting limits}
 *
 * An unknown key, a value of another type and malformed JSON are J2_EINVAL, with an error of code
 * J2_CODE_DATA_READ_ERROR whose second detail is the path of the value ("limits.maxRange").
 * Not to be called while another thread uses the environment.
 */
J2_API j2_status j2_env_configure_json(j2_env* env, const char* json, size_t len, j2_error** err);

/* ---- Loaders: where j2_env_load_template, include, extends and import find a template ----
 *
 * The templates of j2_env_add_template come first, then each directory and callback in the order it was
 * added; the first that has the name wins. A `prefix` limits a loader to the names that start with it, which it
 * gets without the prefix: "mail/" makes "mail/a.j2" the file a.j2 of its directory. NULL or "" is every name.
 * Add directories and callbacks while configuring the environment, as j2_env_configure_json.
 */

/* Adds a template kept in memory, or replaces its text: the next load sees it, unless the setting autoReload
   is off or a template of that name from another loader is in the cache. Any thread may call it at any time */
J2_API j2_status j2_env_add_template(j2_env* env, const char* name, const char* source, size_t len);

/* Adds a directory, whose path is UTF-8. No name leads out of it, not through ".." and not through a symbolic
   link; `root` itself is trusted and need not exist yet, but it is not "". A file whose modification time
   changed, or that is gone, is loaded again, unless autoReload is off */
J2_API j2_status j2_env_add_directory(j2_env* env, const char* prefix, const char* root);

/* What a j2_load_fn returns. Any other value is J2_LOAD_ERROR */
enum
{
    /* After j2_source_set */
    J2_FOUND = 0,
    /* The next loader is asked */
    J2_NOT_FOUND = 1,
    /* The load fails with J2_CODE_USER_CALLABLE_EXCEPTION and the message of j2_source_set_error */
    J2_LOAD_ERROR = 2
};

/* Looks up the template `name`, which is NUL-terminated and also has its length. A template names what it
   includes, so the name may be untrusted text such as "../../etc/passwd": the callback decides what it may reach.
   `name` and `out` live until the callback returns. It may run on several threads at once, and it may use
   the environment as any other code may */
typedef int (*j2_load_fn)(void* ud, const char* name, size_t name_len, j2_source* out);
/* Both copy the text */
J2_API void j2_source_set(j2_source* out, const char* text, size_t len);
J2_API void j2_source_set_error(j2_source* out, const char* message);

/* Adds a callback. The template it finds is kept until the cache drops it, so for one that may change set
   cacheSize to 0. `destroy`, which may be NULL, is called with `ud` once: when the environment and
   every template made with it are freed, by the call that frees the last or, when a callback makes that call, by the
   render it runs in. When this function fails it calls `destroy` before it returns */
J2_API j2_status j2_env_add_loader(j2_env* env, const char* prefix, j2_load_fn load, void* ud, void (*destroy)(void*));

/* ---- Functions, filters, tests and global variables ----
 *
 * Add filters and tests before loading the templates that use them: a loaded template keeps those it names itself,
 * though not those it names to map() or select(). Globals are looked up at each render. Any thread may add
 * them at any time.
 */

/* Answers one call. `args_json` is {"args": [...], "kwargs": {...}} with a NUL after its `len` bytes; a filter or a
   test has the value it is applied to as its first argument. An undefined value is null, a string marked safe is a
   plain string, a tuple or another sequence is an array, and an integer may have any number of digits. A call with
   an argument that JSON has no form for (infinity, a macro, a list inside itself), or whose document is longer than
   the limit maxSequenceSize, fails without calling back.
   Returns J2_OK after one j2_result_set_json or j2_result_set_string, or after none for None. Any other value fails the
   render with J2_CODE_USER_CALLABLE_EXCEPTION and the message of j2_result_set_error.
   The arguments are text a template chose, so treat them as untrusted. `args_json` and `out` live until
   the callback returns. It may run on several threads at once, and it may load and render templates */
typedef int (*j2_function_fn)(void* ud, const char* args_json, size_t len, j2_result* out);
/* All copy the text. The last result set is the one used. A document that cannot be read fails the call, and so does a
   result longer than the limit maxSequenceSize of the template. The arrays and objects of a document count towards
   its maxRenderMemory until the render ends, even when the template keeps none of them. The text
   of j2_result_set_string must be UTF-8; it is escaped as any string where autoescape is on, but not when
   `is_safe` is not 0, so pass that only for markup whose untrusted parts the callback has escaped */
J2_API void j2_result_set_json(j2_result* out, const char* json, size_t len);
J2_API void j2_result_set_string(j2_result* out, const char* text, size_t len, int is_safe);
J2_API void j2_result_set_error(j2_result* out, const char* message);

/* Add a global function, a filter or a test, or replace the one of that name, a built-in one included. `destroy` is
   called as for j2_env_add_loader, for one that was replaced too */
J2_API j2_status j2_env_add_function(j2_env* env, const char* name, j2_function_fn function, void* ud, void (*destroy)(void*));
J2_API j2_status j2_env_add_filter(j2_env* env, const char* name, j2_function_fn function, void* ud, void (*destroy)(void*));
J2_API j2_status j2_env_add_test(j2_env* env, const char* name, j2_function_fn function, void* ud, void (*destroy)(void*));

/* Adds a global variable, any JSON value, or replaces it. It is read as the data of j2_render_json */
J2_API j2_status j2_env_add_global_json(j2_env* env, const char* name, const char* json, size_t len, j2_error** err);

/* ---- Templates ---- */

/* Parses a template. `name` is the one its errors report and autoescapeSelector reads; NULL or "" is a
   template without a name, whose errors say "noname.j2tpl" */
J2_API j2_status j2_template_from_string(j2_env* env, const char* source, size_t len, const char* name, j2_template** out, j2_error** err);
/* Loads a template by its name. A name no loader has is J2_ERROR with J2_CODE_FILE_NOT_FOUND */
J2_API j2_status j2_env_load_template(j2_env* env, const char* name, j2_template** out, j2_error** err);
/* NULL is ignored */
J2_API void j2_template_free(j2_template* tmpl);

/*
 * Renders the template with the members of the JSON object `json` as its variables; `json` NULL with
 * `len` 0 is no variables. The document is untrusted input: at most 128 arrays and objects inside each
 * other, and no array, object, string or number longer than the limit maxSequenceSize. A document that cannot
 * be read is J2_ERROR with J2_CODE_DATA_READ_ERROR.
 * An integer keeps its value, up to 4300 digits. One outside int64 can be printed and compared; to calculate with it the
 * library must be built with JINJA2CPP_WITH_BIGINT=boost, else it is J2_CODE_INTEGER_OUT_OF_RANGE.
 * *out is the output, which the caller frees with j2_string_free, with a NUL after its *out_len bytes;
 * `out_len` may be NULL.
 */
J2_API j2_status j2_render_json(const j2_template* tmpl, const char* json, size_t len, char** out, size_t* out_len, j2_error** err);

/* Takes a piece of the output, not NUL-terminated and valid until the callback returns. A piece may end inside a UTF-8
   character. Returns J2_OK to go on; any other value ends the render, which then fails with
   J2_CODE_USER_CALLABLE_EXCEPTION. It is called on the thread that renders */
typedef int (*j2_write_fn)(void* ud, const char* chunk, size_t len);
/* As j2_render_json, but passes the output to `write` piece by piece as it is made; what a filter or call block
   captures is one piece. What was written before
   a failure stays written: a caller that shows the output must be able to take it back or mark it incomplete */
J2_API j2_status j2_render_json_to(const j2_template* tmpl, const char* json, size_t len, j2_write_fn write, void* ud, j2_error** err);

/* Frees a string this library returned for the caller to free, which free() must not. NULL is ignored */
J2_API void j2_string_free(char* str);

/* ---- Errors ---- */

/* The strings live until j2_error_free. A NULL error has code 0, empty strings, line 0 and column 0 */

/* A J2_CODE_* value */
J2_API int j2_error_code(const j2_error* err);
/* The whole error as text for a person: the place, what happened and the line of the template */
J2_API const char* j2_error_message(const j2_error* err);
/* The name of the template the error is in, or "" when it is in none (bad data or settings) */
J2_API const char* j2_error_file(const j2_error* err);
/* Its line and column in that template, from 1; 0 when it is in none */
J2_API unsigned int j2_error_line(const j2_error* err);
J2_API unsigned int j2_error_column(const j2_error* err);
/* The parts the message was made of, whose meaning the code gives (jinja2::ErrorCode, "ExtraParams"):
   detail 0 of J2_CODE_TEMPLATE_NOT_FOUND is the name, or the names joined with ", ", detail 1 of J2_CODE_RESOURCE_LIMIT_EXCEEDED
   the limit's. NULL from j2_error_detail_count on */
J2_API size_t j2_error_detail_count(const j2_error* err);
J2_API const char* j2_error_detail(const j2_error* err, size_t index);
/* NULL is ignored */
J2_API void j2_error_free(j2_error* err);

#ifdef __cplusplus
}
#endif

#endif /* JINJA2CPP_C_JINJA2CPP_C_H */
