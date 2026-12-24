/* The C API as a C89 program uses it (docs/tasks/0618). No test framework: it must build as plain C */
#if defined(__linux__)
/* For pthread_attr_setstacksize */
#define _POSIX_C_SOURCE 200112L
#include <pthread.h>
#endif
#include <jinja2cpp/c/jinja2cpp_c.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

static void check(int ok, const char* what, int line)
{
    if (!ok)
    {
        ++failures;
        fprintf(stderr, "c_api_test.c:%d: %s\n", line, what);
    }
}
#define CHECK(cond) check((cond) ? 1 : 0, #cond, __LINE__)

static void check_str(const char* got, const char* want, int line)
{
    if (!got || strcmp(got, want) != 0)
    {
        ++failures;
        fprintf(stderr, "c_api_test.c:%d: got '%s', want '%s'\n", line, got ? got : "(null)", want);
    }
}
#define CHECK_STR(got, want) check_str((got), (want), __LINE__)

static j2_env* new_env(int preset, const char* settings)
{
    j2_env* env = NULL;
    j2_error* err = NULL;
    if (j2_env_new(preset, &env) != J2_OK || !env)
    {
        fprintf(stderr, "j2_env_new failed\n");
        exit(1);
    }
    if (settings && j2_env_configure_json(env, settings, strlen(settings), &err) != J2_OK)
    {
        fprintf(stderr, "settings %s: %s\n", settings, j2_error_message(err));
        exit(1);
    }
    return env;
}

/* Renders `source`; the output, or the error's message when it fails (then *code is its code) */
static void check_render(int preset, const char* settings, const char* source, const char* json, const char* want, int want_code, int line)
{
    j2_env* env = new_env(preset, settings);
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    size_t out_len = 99;
    j2_status status = j2_template_from_string(env, source, strlen(source), "test.html", &tmpl, &err);
    /* A template keeps what it needs of its environment */
    j2_env_free(env);
    if (status == J2_OK)
    {
        status = j2_render_json(tmpl, json, json ? strlen(json) : 0, &out, &out_len, &err);
    }
    if (status == J2_OK)
    {
        check_str(out, want, line);
        check(out_len == strlen(want), "output length", line);
        check(want_code == 0, "a failure was expected", line);
        check(err == NULL, "no error on success", line);
    }
    else
    {
        check(status == J2_ERROR, "J2_ERROR", line);
        check(out == NULL, "no output on failure", line);
        check(j2_error_code(err) == want_code, j2_error_message(err), line);
        check(strstr(j2_error_message(err), want) != NULL, j2_error_message(err), line);
    }
    j2_string_free(out);
    j2_error_free(err);
    j2_template_free(tmpl);
}
#define RENDERS(settings, source, json, want) check_render(J2_PRESET_DEFAULT, settings, source, json, want, 0, __LINE__)
#define FAILS(settings, source, json, code, want) check_render(J2_PRESET_DEFAULT, settings, source, json, want, code, __LINE__)

static void test_version(void)
{
    CHECK(j2_abi_version() == J2_ABI_VERSION);
    CHECK(strchr(j2_version_string(), '.') != NULL);
}

/* A program has the values it was compiled with, and the ABI report does not see them (scripts/abi_report.sh): they never
   change. A new constant gets a line here */
static void test_constants(void)
{
    CHECK(J2_ABI_VERSION == 1);
    CHECK(J2_OK == 0);
    CHECK(J2_ERROR == 1);
    CHECK(J2_ENOMEM == 2);
    CHECK(J2_EINVAL == 3);
    CHECK(J2_PRESET_DEFAULT == 0);
    CHECK(J2_PRESET_UNTRUSTED == 1);
    CHECK(J2_CODE_UNSPECIFIED == 0);
    CHECK(J2_CODE_UNEXPECTED_EXCEPTION == 1);
    CHECK(J2_CODE_YET_UNSUPPORTED == 2);
    CHECK(J2_CODE_FILE_NOT_FOUND == 3);
    CHECK(J2_CODE_EXTENSION_DISABLED == 4);
    CHECK(J2_CODE_TEMPLATE_ENV_ABSENT == 5);
    CHECK(J2_CODE_TEMPLATE_NOT_FOUND == 6);
    CHECK(J2_CODE_TEMPLATE_NOT_PARSED == 7);
    CHECK(J2_CODE_INVALID_VALUE_TYPE == 8);
    CHECK(J2_CODE_INVALID_TEMPLATE_NAME == 9);
    CHECK(J2_CODE_METADATA_PARSE_ERROR == 10);
    CHECK(J2_CODE_UNDEFINED_ERROR == 11);
    CHECK(J2_CODE_RECURSION_LIMIT_EXCEEDED == 12);
    CHECK(J2_CODE_UNKNOWN_FILTER == 13);
    CHECK(J2_CODE_UNKNOWN_TEST == 14);
    CHECK(J2_CODE_USER_CALLABLE_EXCEPTION == 15);
    CHECK(J2_CODE_INTEGER_OUT_OF_RANGE == 16);
    CHECK(J2_CODE_TEMPLATE_RUNTIME_ERROR == 17);
    CHECK(J2_CODE_RESOURCE_LIMIT_EXCEEDED == 18);
    CHECK(J2_CODE_TEMPLATE_EXPIRED == 19);
    CHECK(J2_CODE_DATA_READ_ERROR == 20);
    CHECK(J2_CODE_SECURITY_ERROR == 21);
    CHECK(J2_CODE_EXPECTED_STRING_LITERAL == 1001);
    CHECK(J2_CODE_EXPECTED_IDENTIFIER == 1002);
    CHECK(J2_CODE_EXPECTED_SQUARE_BRACKET == 1003);
    CHECK(J2_CODE_EXPECTED_ROUND_BRACKET == 1004);
    CHECK(J2_CODE_EXPECTED_CURLY_BRACKET == 1005);
    CHECK(J2_CODE_EXPECTED_TOKEN == 1006);
    CHECK(J2_CODE_EXPECTED_EXPRESSION == 1007);
    CHECK(J2_CODE_EXPECTED_END_OF_STATEMENT == 1008);
    CHECK(J2_CODE_EXPECTED_RAW_END == 1009);
    CHECK(J2_CODE_EXPECTED_META_END == 1010);
    CHECK(J2_CODE_UNEXPECTED_TOKEN == 1011);
    CHECK(J2_CODE_UNEXPECTED_STATEMENT == 1012);
    CHECK(J2_CODE_UNEXPECTED_COMMENT_BEGIN == 1013);
    CHECK(J2_CODE_UNEXPECTED_COMMENT_END == 1014);
    CHECK(J2_CODE_UNEXPECTED_EXPR_BEGIN == 1015);
    CHECK(J2_CODE_UNEXPECTED_EXPR_END == 1016);
    CHECK(J2_CODE_UNEXPECTED_STMT_BEGIN == 1017);
    CHECK(J2_CODE_UNEXPECTED_STMT_END == 1018);
    CHECK(J2_CODE_UNEXPECTED_RAW_BEGIN == 1019);
    CHECK(J2_CODE_UNEXPECTED_RAW_END == 1020);
    CHECK(J2_CODE_UNEXPECTED_META_BEGIN == 1021);
    CHECK(J2_CODE_UNEXPECTED_META_END == 1022);
    CHECK(J2_CODE_TEMPLATE_SYNTAX_ERROR == 1023);
    CHECK(J2_CODE_TEMPLATE_ASSERTION_ERROR == 1024);
    CHECK(J2_FOUND == 0);
    CHECK(J2_NOT_FOUND == 1);
    CHECK(J2_LOAD_ERROR == 2);
}

static void test_render(void)
{
    RENDERS(NULL, "Hello {{ name }}!", "{\"name\": \"World\"}", "Hello World!");
    RENDERS(NULL, "", NULL, "");
    RENDERS(NULL, "{{ a.b[1] }}|{{ f }}|{{ t }}|{{ n }}", "{\"a\": {\"b\": [1, 2]}, \"f\": 1.5, \"t\": true, \"n\": null}", "2|1.5|True|None");
    RENDERS(NULL, "{{ u|length }}", "{\"u\": \"\\u00e9\\ud83d\\ude00\"}", "2");
    RENDERS(NULL, "[{{ missing }}]", "{}", "[]");
}

/* A NUL inside a source, a value and the output is a character like any other */
static void test_embedded_nul(void)
{
    static const char source[] = "a\0b{{ x }}";
    static const char json[] = "{\"x\": \"c\\u0000d\"}";
    j2_env* env = new_env(J2_PRESET_DEFAULT, NULL);
    j2_template* tmpl = NULL;
    char* out = NULL;
    size_t out_len = 0;
    CHECK(j2_template_from_string(env, source, sizeof(source) - 1, NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json(tmpl, json, sizeof(json) - 1, &out, &out_len, NULL) == J2_OK);
    CHECK(out_len == 6 && out && memcmp(out, "a\0bc\0d", 7) == 0);
    j2_string_free(out);
    j2_template_free(tmpl);
    j2_env_free(env);
}

static void test_errors(void)
{
    j2_env* env = new_env(J2_PRESET_DEFAULT, NULL);
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    static const char broken[] = "line one\n{{ 1 + }}";
    static const char unknown[] = "{{ 1|nosuch }}";
    static const char late[] = "one\ntwo {{ missing.attr }}";

    CHECK(j2_template_from_string(env, broken, sizeof(broken) - 1, "page.j2", &tmpl, &err) == J2_ERROR);
    CHECK(tmpl == NULL && err != NULL);
    CHECK(j2_error_code(err) == J2_CODE_EXPECTED_EXPRESSION || j2_error_code(err) == J2_CODE_UNEXPECTED_TOKEN);
    CHECK_STR(j2_error_file(err), "page.j2");
    CHECK(j2_error_line(err) == 2 && j2_error_column(err) > 1);
    CHECK(strstr(j2_error_message(err), "page.j2:2:") != NULL);
    j2_error_free(err);

    CHECK(j2_template_from_string(env, unknown, sizeof(unknown) - 1, NULL, &tmpl, &err) == J2_ERROR);
    CHECK(j2_error_code(err) == J2_CODE_UNKNOWN_FILTER);
    CHECK(j2_error_detail_count(err) >= 1);
    CHECK_STR(j2_error_detail(err, 0), "nosuch");
    CHECK(j2_error_detail(err, j2_error_detail_count(err)) == NULL);
    j2_error_free(err);

    CHECK(j2_template_from_string(env, late, sizeof(late) - 1, "late", &tmpl, &err) == J2_OK);
    CHECK(err == NULL);
    CHECK(j2_render_json(tmpl, NULL, 0, &out, NULL, &err) == J2_ERROR);
    CHECK(out == NULL);
    CHECK(j2_error_code(err) == J2_CODE_UNDEFINED_ERROR);
    CHECK_STR(j2_error_file(err), "late");
    CHECK(j2_error_line(err) == 2);
    j2_error_free(err);
    /* The error is optional */
    CHECK(j2_render_json(tmpl, NULL, 0, &out, NULL, NULL) == J2_ERROR);
    j2_template_free(tmpl);
    j2_env_free(env);
}

/* Details are text whatever the engine keeps */
static void check_detail(const char* source, int code, size_t index, const char* want, int line)
{
    j2_env* env = new_env(J2_PRESET_DEFAULT, NULL);
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    check(j2_template_from_string(env, source, strlen(source), NULL, &tmpl, NULL) == J2_OK, source, line);
    check(j2_render_json(tmpl, NULL, 0, &out, NULL, &err) == J2_ERROR, source, line);
    check(j2_error_code(err) == code, source, line);
    check_str(j2_error_detail(err, index), want, line);
    check_str(j2_error_file(err), "noname.j2tpl", line);
    j2_error_free(err);
    j2_template_free(tmpl);
    j2_env_free(env);
}

static void test_details(void)
{
    check_detail("{% include 'nope' %}", J2_CODE_TEMPLATE_NOT_FOUND, 0, "nope", __LINE__);
    check_detail("{% include ['a', 'b'] %}", J2_CODE_TEMPLATE_NOT_FOUND, 0, "a, b", __LINE__);
    check_detail("{{ {}.pop('k') }}", J2_CODE_TEMPLATE_RUNTIME_ERROR, 1, "KeyError", __LINE__);
    check_detail("{{ {}.pop('k') }}", J2_CODE_TEMPLATE_RUNTIME_ERROR, 2, "k", __LINE__);
    check_detail("{{ {}.pop(none) }}", J2_CODE_TEMPLATE_RUNTIME_ERROR, 2, "None", __LINE__);
    check_detail("{{ {}.pop(true) }}", J2_CODE_TEMPLATE_RUNTIME_ERROR, 2, "True", __LINE__);
    check_detail("{{ {}.pop(5) }}", J2_CODE_TEMPLATE_RUNTIME_ERROR, 2, "5", __LINE__);
    check_detail("{{ {}.pop(1.0) }}", J2_CODE_TEMPLATE_RUNTIME_ERROR, 2, "1.0", __LINE__);
    FAILS(NULL, "{% include 'nope' %}", NULL, J2_CODE_TEMPLATE_NOT_FOUND, "not found: nope");
}

/* A name that comes from the data is in the message and the detail */
static void test_names_from_data(void)
{
    static const char source[] = "{% include [n, 'other'] %}";
    static const char json[] = "{\"n\": \"a name too long for a small buffer.html\"}";
    j2_env* env = new_env(J2_PRESET_DEFAULT, NULL);
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    CHECK(j2_template_from_string(env, source, strlen(source), NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json(tmpl, json, strlen(json), &out, NULL, &err) == J2_ERROR);
    CHECK(strstr(j2_error_message(err), "Template(s) not found: a name too long for a small buffer.html, other") != NULL);
    CHECK_STR(j2_error_detail(err, 0), "a name too long for a small buffer.html, other");
    j2_error_free(err);
    j2_template_free(tmpl);
    j2_env_free(env);
}

/* Text a template chooses neither overflows the stack nor grows without a bound in an error */
static void test_hostile_names(void)
{
    static const char* const sources[] = {
        "{% set ns = namespace(t=1) %}{% for i in range(3000) %}{% set ns.t = (ns.t,) %}{% endfor %}{% include [ns.t] %}",
        "{% set ns = namespace(t=1) %}{% for i in range(3000) %}{% set ns.t = (ns.t,) %}{% endfor %}{% include ns.t %}",
        "{% include ['x' * 100000] * 1000 %}",
        "{% extends 'x' * 1000000 %}"
    };
    size_t i;
    for (i = 0; i < sizeof(sources) / sizeof(sources[0]); ++i)
    {
        j2_env* env = new_env(J2_PRESET_UNTRUSTED, NULL);
        j2_template* tmpl = NULL;
        j2_error* err = NULL;
        char* out = NULL;
        CHECK(j2_template_from_string(env, sources[i], strlen(sources[i]), NULL, &tmpl, NULL) == J2_OK);
        CHECK(j2_render_json(tmpl, NULL, 0, &out, NULL, &err) == J2_ERROR);
        CHECK(strlen(j2_error_message(err)) < 20000);
        /* A small stack, as MSVC's 1 MiB, may end the nesting first */
        CHECK(strstr(j2_error_message(err), "...") != NULL || j2_error_code(err) == J2_CODE_RECURSION_LIMIT_EXCEEDED);
        j2_error_free(err);
        j2_template_free(tmpl);
        j2_env_free(env);
    }
}

static void test_bad_data(void)
{
    char deep[600];
    size_t i;
    FAILS(NULL, "x", "", J2_CODE_DATA_READ_ERROR, "Expecting value: line 1 column 1 (char 0)");
    FAILS(NULL, "x", "[1]", J2_CODE_DATA_READ_ERROR, "Expecting an object");
    FAILS(NULL, "x", "{\"a\": }", J2_CODE_DATA_READ_ERROR, "Expecting value: line 1 column 7 (char 6)");
    FAILS(NULL, "x", "{\"a\": 1} 2", J2_CODE_DATA_READ_ERROR, "Extra data");
    FAILS(NULL, "x", "{\"a\": NaN}", J2_CODE_DATA_READ_ERROR, "Expecting value");
    FAILS(NULL, "x", "{\"a\": \"\xff\"}", J2_CODE_DATA_READ_ERROR, "Invalid UTF-8");
    /* The environment's own limit bounds the data */
    FAILS("{\"limits\": {\"maxSequenceSize\": 3}}", "x", "{\"a\": [1, 2, 3, 4]}", J2_CODE_DATA_READ_ERROR, "Too many items");
    RENDERS("{\"limits\": {\"maxSequenceSize\": 3}}", "{{ a[2] }}", "{\"a\": [1, 2, 3]}", "3");
    memcpy(deep, "{\"a\": ", 6);
    for (i = 6; i < sizeof(deep) - 1; ++i)
    {
        deep[i] = '[';
    }
    deep[i] = '\0';
    FAILS(NULL, "x", deep, J2_CODE_DATA_READ_ERROR, "Nesting too deep");
}

static void test_presets(void)
{
    static const char source[] = "{{ x }}{% for i in range(100001) %}{% endfor %}";
    j2_env* env = NULL;
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;

    RENDERS(NULL, "{{ x }}", "{\"x\": \"<b>\"}", "<b>");
    check_render(J2_PRESET_UNTRUSTED, NULL, "{{ x }}", "{\"x\": \"<b>\"}", "&lt;b&gt;", 0, __LINE__);
    check_render(J2_PRESET_UNTRUSTED, NULL, source, NULL, "range", J2_CODE_RESOURCE_LIMIT_EXCEEDED, __LINE__);
    CHECK(j2_env_new(17, &env) == J2_EINVAL);
    CHECK(env == NULL);

    env = new_env(J2_PRESET_UNTRUSTED, NULL);
    CHECK(j2_template_from_string(env, source, sizeof(source) - 1, NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json(tmpl, NULL, 0, &out, NULL, &err) == J2_ERROR);
    CHECK_STR(j2_error_detail(err, 1), "maxRange");
    j2_error_free(err);
    j2_template_free(tmpl);
    j2_env_free(env);
}

static void check_bad_settings(const char* json, const char* message, const char* path, int line)
{
    j2_env* env = new_env(J2_PRESET_DEFAULT, "{\"trimBlocks\": true}");
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    static const char source[] = "{% if 1 %}\nx{% endif %}";
    check(j2_env_configure_json(env, json, strlen(json), &err) == J2_EINVAL, "J2_EINVAL", line);
    check(j2_error_code(err) == J2_CODE_DATA_READ_ERROR, "code", line);
    check(strstr(j2_error_message(err), message) != NULL, j2_error_message(err), line);
    check_str(j2_error_detail(err, 1), path, line);
    check(j2_error_line(err) == 0, "no line", line);
    j2_error_free(err);
    /* Nothing changed: trimBlocks is still on */
    CHECK(j2_template_from_string(env, source, sizeof(source) - 1, NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json(tmpl, NULL, 0, &out, NULL, NULL) == J2_OK);
    check_str(out, "x", line);
    j2_string_free(out);
    j2_template_free(tmpl);
    j2_env_free(env);
}
#define BAD_SETTINGS(json, message, path) check_bad_settings(json, message, path, __LINE__)

/* strcat, which MSVC warns about */
static void append(char* text, const char* more)
{
    memcpy(text + strlen(text), more, strlen(more) + 1);
}

/* The template fails with the limit and not without it */
static void check_limit(const char* name, const char* value, const char* source, int code, int line)
{
    char settings[100] = "";
    j2_env* env = new_env(J2_PRESET_DEFAULT, NULL);
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    j2_status status = J2_OK;
    append(settings, "{\"limits\": {\"");
    append(settings, name);
    append(settings, "\": ");
    append(settings, value);
    append(settings, "}}");
    check(j2_env_configure_json(env, settings, strlen(settings), NULL) == J2_OK, name, line);
    status = j2_template_from_string(env, source, strlen(source), NULL, &tmpl, &err);
    if (status == J2_OK)
    {
        status = j2_render_json(tmpl, NULL, 0, &out, NULL, &err);
    }
    check(status == J2_ERROR && j2_error_code(err) == code, name, line);
    if (code == J2_CODE_RESOURCE_LIMIT_EXCEEDED)
    {
        check_str(j2_error_detail(err, 1), name, line);
    }
    j2_string_free(out);
    j2_error_free(err);
    j2_template_free(tmpl);
    j2_env_free(env);
}
#define LIMIT(name, value, source, code) check_limit(name, value, source, code, __LINE__)

static void test_settings(void)
{
    RENDERS("{\"trimBlocks\": true, \"lstripBlocks\": true}", "  {% if 1 %}\nx{% endif %}", NULL, "x");
    RENDERS("{\"keepTrailingNewline\": true}", "x\n", NULL, "x\n");
    RENDERS("{\"newlineSequence\": \"\\r\\n\"}", "a\nb", NULL, "a\r\nb");
    RENDERS("{\"variableStartString\": \"<<\", \"variableEndString\": \">>\"}", "<< 1 >>{{ 2 }}", NULL, "1{{ 2 }}");
    RENDERS("{\"blockStartString\": \"<%\", \"blockEndString\": \"%>\"}", "<% if 1 %>y<% endif %>", NULL, "y");
    RENDERS("{\"commentStartString\": \"<!\", \"commentEndString\": \"!>\"}", "a<! no !>b", NULL, "ab");
    RENDERS("{\"lineStatementPrefix\": \"%\", \"lineCommentPrefix\": \"##\"}", "% if 1\nx ## no\n% endif", NULL, "x\n");
    RENDERS("{\"undefinedPolicy\": \"chainable\"}", "[{{ a.b.c }}]", NULL, "[]");
    RENDERS("{\"undefinedPolicy\": \"debug\"}", "{{ a }}", NULL, "{{ a }}");
    FAILS("{\"undefinedPolicy\": \"strict\"}", "{{ a }}", NULL, J2_CODE_UNDEFINED_ERROR, "'a' is undefined");
    RENDERS("{\"templateLookup\": \"everyUse\", \"cacheSize\": -1, \"autoReload\": false}", "x", NULL, "x");
    RENDERS("{\"autoescape\": true}", "{{ '<' }}", NULL, "&lt;");
    /* The template of these checks is test.html */
    RENDERS("{\"autoescapeSelector\": {}}", "{{ '<' }}", NULL, "&lt;");
    RENDERS("{\"autoescapeSelector\": {\"enabledExtensions\": [\"xml\"]}}", "{{ '<' }}", NULL, "<");
    RENDERS("{\"autoescapeSelector\": {\"disabledExtensions\": [\"js\"], \"enabledExtensions\": [], \"defaultValue\": true, \"defaultForString\": false}}", "{{ '<' }}", NULL, "&lt;");
    RENDERS("{\"autoescape\": false, \"autoescapeSelector\": null}", "{{ '<' }}", NULL, "<");
    RENDERS("{\"extensions\": {\"loopControls\": true, \"doStatement\": true}}", "{% for i in [1, 2] %}{{ i }}{% break %}{% endfor %}{% do 1 %}", NULL, "1");
    RENDERS("{\"extensions\": {\"i18n\": true, \"i18nTrimmed\": true, \"i18nNewstyle\": false}}", "{% trans %}\n a\n b\n{% endtrans %}", NULL, "a b");
    FAILS("{\"immutableContainers\": true}", "{{ [1].append(2) }}", NULL, J2_CODE_SECURITY_ERROR, "append");
    FAILS("{\"limits\": {\"maxOutputSize\": 2}}", "abc{{ 1 }}", NULL, J2_CODE_RESOURCE_LIMIT_EXCEEDED, "");
    /* Every limit alone stops the template that passes it, and no template passes another */
    LIMIT("maxRange", "2", "{% for i in range(3) %}{% endfor %}", J2_CODE_RESOURCE_LIMIT_EXCEEDED);
    LIMIT("maxSequenceSize", "2", "{{ [0] * 3 }}", J2_CODE_RESOURCE_LIMIT_EXCEEDED);
    LIMIT("maxOutputSize", "2", "{{ 1 }}{{ 2 }}{{ 3 }}", J2_CODE_RESOURCE_LIMIT_EXCEEDED);
    LIMIT("maxTemplateSize", "2", "abc", J2_CODE_RESOURCE_LIMIT_EXCEEDED);
    LIMIT("maxRenderSteps", "5", "{% for i in 'abcdefghij' %}{{ i }}{% endfor %}", J2_CODE_RESOURCE_LIMIT_EXCEEDED);
    LIMIT("maxRenderTime", "1", "{% for i in range(100000000) %}{% endfor %}", J2_CODE_RESOURCE_LIMIT_EXCEEDED);
    LIMIT("maxRenderMemory", "2000", "{% set x = ['a' * 10000, 'b' * 10000] %}{% for i in 'abc' %}{% endfor %}", J2_CODE_RESOURCE_LIMIT_EXCEEDED);
    LIMIT("maxRenderDepth", "3", "{% macro m(n) %}{% if n %}{{ m(n - 1) }}{% endif %}{% endmacro %}{{ m(5) }}", J2_CODE_RECURSION_LIMIT_EXCEEDED);
    LIMIT("maxExpressionDepth", "2", "{{ (((1))) }}", J2_CODE_RECURSION_LIMIT_EXCEEDED);
    LIMIT("maxExpressionOperators", "2", "{{ 1 + 1 + 1 + 1 + 1 }}", J2_CODE_RECURSION_LIMIT_EXCEEDED);
    LIMIT("maxBlockNesting", "2", "{% if 1 %}{% if 1 %}{% if 1 %}{% endif %}{% endif %}{% endif %}", J2_CODE_RECURSION_LIMIT_EXCEEDED);
    RENDERS("{\"limits\": {\"maxTemplateLoads\": 9223372036854775807}}", "x", NULL, "x");

    BAD_SETTINGS("{\"trimBlocks\": false, \"trim_blocks\": true}", "trim_blocks: unknown setting", "trim_blocks");
    BAD_SETTINGS("{\"trimBlocks\": false, \"limits\": {\"maxRange\": 1, \"range\": 2}}", "unknown setting", "limits.range");
    BAD_SETTINGS("{\"trimBlocks\": 0}", "expected true or false", "trimBlocks");
    BAD_SETTINGS("{\"newlineSequence\": 1}", "expected a string", "newlineSequence");
    BAD_SETTINGS("{\"cacheSize\": 1.5}", "expected an integer", "cacheSize");
    BAD_SETTINGS("{\"cacheSize\": 4294967296}", "out of range", "cacheSize");
    BAD_SETTINGS("{\"limits\": {\"maxRenderDepth\": 4294967296}}", "out of range", "limits.maxRenderDepth");
    BAD_SETTINGS("{\"limits\": {\"maxRange\": -1}}", "out of range", "limits.maxRange");
    BAD_SETTINGS("{\"limits\": 5}", "expected an object", "limits");
    BAD_SETTINGS("{\"undefinedPolicy\": \"Strict\"}", "expected \"default\", \"strict\", \"chainable\", \"debug\"", "undefinedPolicy");
    BAD_SETTINGS("{\"autoescapeSelector\": {\"enabledExtensions\": [\"a\", 1]}}", "expected a string", "autoescapeSelector.enabledExtensions[1]");
    BAD_SETTINGS("{\"autoescapeSelector\": {\"enabledExtensions\": \"a\"}}", "expected an array of strings", "autoescapeSelector.enabledExtensions");
    BAD_SETTINGS("{", "Expecting property name", "");
    BAD_SETTINGS("[]", "Expecting an object", "");
}

/* Settings apply to the templates made after them */
static void test_settings_order(void)
{
    static const char source[] = "{{ '<' }}";
    static const char on[] = "{\"autoescape\": true}";
    j2_env* env = new_env(J2_PRESET_DEFAULT, NULL);
    j2_template* before = NULL;
    j2_template* after = NULL;
    char* out = NULL;
    CHECK(j2_template_from_string(env, source, sizeof(source) - 1, NULL, &before, NULL) == J2_OK);
    CHECK(j2_env_configure_json(env, on, sizeof(on) - 1, NULL) == J2_OK);
    CHECK(j2_template_from_string(env, source, sizeof(source) - 1, NULL, &after, NULL) == J2_OK);
    CHECK(j2_render_json(before, NULL, 0, &out, NULL, NULL) == J2_OK);
    CHECK_STR(out, "<");
    j2_string_free(out);
    CHECK(j2_render_json(after, NULL, 0, &out, NULL, NULL) == J2_OK);
    CHECK_STR(out, "&lt;");
    j2_string_free(out);
    j2_template_free(before);
    j2_template_free(after);
    j2_env_free(env);
}

static void test_misuse(void)
{
    j2_env* env = new_env(J2_PRESET_DEFAULT, NULL);
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    CHECK(j2_env_new(J2_PRESET_DEFAULT, NULL) == J2_EINVAL);
    CHECK(j2_env_configure_json(NULL, "{}", 2, &err) == J2_EINVAL);
    CHECK(err != NULL && strstr(j2_error_message(err), "NULL") != NULL);
    j2_error_free(err);
    CHECK(j2_env_configure_json(env, NULL, 0, NULL) == J2_EINVAL);
    CHECK(j2_template_from_string(NULL, "x", 1, NULL, &tmpl, NULL) == J2_EINVAL);
    CHECK(j2_template_from_string(env, "x", 1, NULL, NULL, NULL) == J2_EINVAL);
    CHECK(j2_template_from_string(env, NULL, 1, NULL, &tmpl, NULL) == J2_EINVAL);
    CHECK(tmpl == NULL);
    CHECK(j2_template_from_string(env, NULL, 0, NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json(NULL, NULL, 0, &out, NULL, NULL) == J2_EINVAL);
    CHECK(j2_render_json(tmpl, NULL, 5, &out, NULL, NULL) == J2_EINVAL);
    CHECK(j2_render_json(tmpl, NULL, 0, NULL, NULL, NULL) == J2_EINVAL);
    CHECK(out == NULL);
    j2_template_free(tmpl);
    /* A length no string has */
    CHECK(j2_template_from_string(env, "x", (size_t)-1, NULL, &tmpl, &err) == J2_EINVAL);
    CHECK(j2_error_line(err) == 0 && j2_error_column(err) == 0);
    j2_error_free(err);
    j2_env_free(env);

    j2_env_free(NULL);
    j2_template_free(NULL);
    j2_string_free(NULL);
    j2_error_free(NULL);
    CHECK(j2_error_code(NULL) == 0 && j2_error_line(NULL) == 0 && j2_error_column(NULL) == 0);
    CHECK_STR(j2_error_message(NULL), "");
    CHECK_STR(j2_error_file(NULL), "");
    CHECK(j2_error_detail_count(NULL) == 0 && j2_error_detail(NULL, 0) == NULL);
}

/* An integer is exact at any size, up to the digits Python's json reads */
static void test_exact_integers(void)
{
    static char json[4400];
    j2_env* env = new_env(J2_PRESET_DEFAULT, NULL);
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    RENDERS(NULL, "{{ a }} {{ b }}", "{\"a\": 18446744073709551615, \"b\": -9223372036854775808}", "18446744073709551615 -9223372036854775808");
    RENDERS(NULL, "{{ a }} {{ b }}", "{\"a\": 9223372036854775808, \"b\": -9223372036854775809}", "9223372036854775808 -9223372036854775809");
    RENDERS(NULL, "{{ a }} {{ b }}", "{\"a\": 123456789012345678901234567890, \"b\": 1e2}", "123456789012345678901234567890 100.0");

    CHECK(j2_template_from_string(env, "{{ a }}", 7, NULL, &tmpl, NULL) == J2_OK);
    memcpy(json, "{\"a\":-", 6);
    memset(json + 6, '7', 4300);
    json[4306] = '}';
    CHECK(j2_render_json(tmpl, json, 4307, &out, NULL, NULL) == J2_OK);
    CHECK(out && strlen(out) == 4301);
    j2_string_free(out);
    json[4306] = '7';
    json[4307] = '}';
    CHECK(j2_render_json(tmpl, json, 4308, &out, NULL, &err) == J2_ERROR);
    CHECK(j2_error_code(err) == J2_CODE_DATA_READ_ERROR);
    CHECK(strstr(j2_error_message(err), "Integer of more than 4300 digits") != NULL);
    j2_error_free(err);
    j2_template_free(tmpl);
    j2_env_free(env);
}

static void add_template(j2_env* env, const char* name, const char* source)
{
    CHECK(j2_env_add_template(env, name, source, strlen(source)) == J2_OK);
}

static void write_file(const char* path, const char* text)
{
#ifdef _MSC_VER
    FILE* file = NULL;
    if (fopen_s(&file, path, "wb") != 0)
    {
        file = NULL;
    }
#else
    FILE* file = fopen(path, "wb");
#endif
    CHECK(file != NULL);
    if (file)
    {
        CHECK(fwrite(text, 1, strlen(text), file) == strlen(text));
        CHECK(fclose(file) == 0);
    }
}

/* Loads and renders a template by name: `want` is its output, or a part of the message when `code` is not 0 */
static void check_load(j2_env* env, const char* name, const char* json, const char* want, int code, int line)
{
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    j2_status status = j2_env_load_template(env, name, &tmpl, &err);
    if (status == J2_OK)
    {
        status = j2_render_json(tmpl, json, json ? strlen(json) : 0, &out, NULL, &err);
    }
    if (code == 0)
    {
        check(status == J2_OK, j2_error_message(err), line);
        check_str(out, want, line);
    }
    else
    {
        check(status == J2_ERROR, "J2_ERROR", line);
        check(j2_error_code(err) == code, j2_error_message(err), line);
        check(strstr(j2_error_message(err), want) != NULL, j2_error_message(err), line);
    }
    j2_string_free(out);
    j2_error_free(err);
    j2_template_free(tmpl);
}
#define LOADS(env, name, json, want) check_load(env, name, json, want, 0, __LINE__)
#define LOAD_FAILS(env, name, code, want) check_load(env, name, NULL, want, code, __LINE__)

static void test_templates_in_memory(void)
{
    j2_env* env = new_env(J2_PRESET_DEFAULT, NULL);
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    add_template(env, "base", "<{% block b %}{% endblock %}>");
    add_template(env, "page", "{% extends 'base' %}{% block b %}{{ x }}{% endblock %}");
    LOADS(env, "page", "{\"x\": 1}", "<1>");
    /* A new text replaces the cached one, for the template itself and for what includes it */
    add_template(env, "base", "[{% block b %}{% endblock %}]");
    LOADS(env, "page", "{\"x\": 1}", "[1]");
    add_template(env, "page", "new");
    LOADS(env, "page", NULL, "new");
    add_template(env, "", "unnamed");
    LOADS(env, "", NULL, "unnamed");

    CHECK(j2_env_load_template(env, "absent", &tmpl, &err) == J2_ERROR);
    CHECK(tmpl == NULL && j2_error_code(err) == J2_CODE_FILE_NOT_FOUND);
    CHECK_STR(j2_error_detail(err, 0), "absent");
    j2_error_free(err);
    err = NULL;
    /* An error has the place in the file it is in */
    add_template(env, "broken", "ok\n  {{ x + }}");
    CHECK(j2_env_load_template(env, "broken", &tmpl, &err) == J2_ERROR);
    CHECK_STR(j2_error_file(err), "broken");
    CHECK(j2_error_line(err) == 2 && j2_error_column(err) > 2);
    j2_error_free(err);

    CHECK(j2_env_add_template(NULL, "a", "", 0) == J2_EINVAL);
    CHECK(j2_env_add_template(env, NULL, "", 0) == J2_EINVAL);
    CHECK(j2_env_add_template(env, "a", NULL, 1) == J2_EINVAL);
    CHECK(j2_env_load_template(NULL, "a", &tmpl, NULL) == J2_EINVAL);
    CHECK(j2_env_load_template(env, NULL, &tmpl, NULL) == J2_EINVAL);
    CHECK(j2_env_load_template(env, "a", NULL, NULL) == J2_EINVAL);
    j2_env_free(env);
}

/* The current directory is the build's */
static void test_directory(void)
{
    j2_env* env = new_env(J2_PRESET_UNTRUSTED, NULL);
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    write_file("c_api_page.html", "{% for u in users %}{{ u }};{% endfor %}{% include 'c_api_part.html' %}");
    write_file("c_api_part.html", "\n{{ users.first.second }}");
    CHECK(j2_env_add_directory(env, NULL, ".") == J2_OK);
    CHECK(j2_env_add_directory(env, "site/", ".") == J2_OK);
    LOADS(env, "site/c_api_part.html", "{\"users\": {\"first\": {\"second\": \"<\"}}}", "\n&lt;");
    LOAD_FAILS(env, "site/", J2_CODE_FILE_NOT_FOUND, "");
    LOAD_FAILS(env, "../CMakeLists.txt", J2_CODE_FILE_NOT_FOUND, "");
    LOAD_FAILS(env, "site/../../CMakeLists.txt", J2_CODE_FILE_NOT_FOUND, "");
    LOAD_FAILS(env, "/etc/passwd", J2_CODE_FILE_NOT_FOUND, "");

    /* The error of an included file has that file's name */
    CHECK(j2_env_load_template(env, "c_api_page.html", &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json(tmpl, "{\"users\": [1, 2]}", 17, &out, NULL, &err) == J2_ERROR);
    CHECK(j2_error_code(err) == J2_CODE_UNDEFINED_ERROR);
    CHECK_STR(j2_error_file(err), "c_api_part.html");
    CHECK(j2_error_line(err) == 2);
    j2_error_free(err);
    j2_template_free(tmpl);
    CHECK(j2_env_add_directory(NULL, NULL, ".") == J2_EINVAL);
    CHECK(j2_env_add_directory(env, NULL, NULL) == J2_EINVAL);
    CHECK(j2_env_add_directory(env, NULL, "") == J2_EINVAL);
    j2_env_free(env);
    remove("c_api_page.html");
    remove("c_api_part.html");
}

typedef struct
{
    int loads;
    int destroyed;
} loader_state;

static int load(void* ud, const char* name, size_t name_len, j2_source* out)
{
    loader_state* state = (loader_state*)ud;
    ++state->loads;
    CHECK(strlen(name) == name_len);
    if (strcmp(name, "good") == 0)
    {
        j2_source_set(out, "loaded {{ x }}", 14);
        return J2_FOUND;
    }
    if (strcmp(name, "empty") == 0)
    {
        j2_source_set(out, NULL, 0);
        return J2_FOUND;
    }
    if (strcmp(name, "fails") == 0)
    {
        j2_source_set_error(out, "the database is away");
        return J2_LOAD_ERROR;
    }
    if (strcmp(name, "silent") == 0)
    {
        return 77;
    }
    if (strcmp(name, "forgets") == 0)
    {
        return J2_FOUND;
    }
    return J2_NOT_FOUND;
}

static void destroy(void* ud)
{
    ++((loader_state*)ud)->destroyed;
}

static void test_loader(void)
{
    loader_state state = { 0, 0 };
    loader_state second = { 0, 0 };
    j2_env* env = new_env(J2_PRESET_DEFAULT, NULL);
    j2_template* tmpl = NULL;
    char* out = NULL;
    CHECK(j2_env_add_loader(env, "db/", load, &state, destroy) == J2_OK);
    add_template(env, "tries", "{% include ['db/absent', 'db/good'] %}");
    add_template(env, "ignores", "[{% include 'db/absent' ignore missing %}]");
    add_template(env, "hides", "[{% include 'db/fails' ignore missing %}]");
    LOADS(env, "db/good", "{\"x\": 1}", "loaded 1");
    LOADS(env, "db/empty", NULL, "");
    LOADS(env, "tries", "{\"x\": 2}", "loaded 2");
    LOADS(env, "ignores", NULL, "[]");
    /* A failure is not a missing template */
    LOAD_FAILS(env, "hides", J2_CODE_USER_CALLABLE_EXCEPTION, "the database is away");
    LOAD_FAILS(env, "db/fails", J2_CODE_USER_CALLABLE_EXCEPTION, "the database is away");
    LOAD_FAILS(env, "db/silent", J2_CODE_USER_CALLABLE_EXCEPTION, "the loader failed");
    LOAD_FAILS(env, "db/forgets", J2_CODE_USER_CALLABLE_EXCEPTION, "J2_FOUND without a source");
    LOAD_FAILS(env, "db/absent", J2_CODE_FILE_NOT_FOUND, "db/absent");
    /* Not its prefix */
    state.loads = 0;
    LOAD_FAILS(env, "good", J2_CODE_FILE_NOT_FOUND, "good");
    CHECK(state.loads == 0);
    /* What it found is cached */
    LOADS(env, "db/good", "{\"x\": 3}", "loaded 3");
    CHECK(state.loads == 0);

    /* The first loader that has the name wins, and the environment's own templates come first */
    CHECK(j2_env_add_loader(env, NULL, load, &second, destroy) == J2_OK);
    add_template(env, "good", "own");
    LOADS(env, "good", NULL, "own");
    LOADS(env, "empty", NULL, "");
    CHECK(second.loads == 1);
    /* ... unless another loader's template of that name is already cached */
    add_template(env, "empty", "own");
    LOADS(env, "empty", NULL, "");

    /* A template keeps the loader of its environment */
    CHECK(j2_template_from_string(env, "{% include 'db/good' %}", 23, NULL, &tmpl, NULL) == J2_OK);
    j2_env_free(env);
    CHECK(state.destroyed == 0);
    CHECK(j2_render_json(tmpl, "{\"x\": 4}", 8, &out, NULL, NULL) == J2_OK);
    CHECK_STR(out, "loaded 4");
    j2_string_free(out);
    j2_template_free(tmpl);
    CHECK(state.destroyed == 1 && second.destroyed == 1);

    /* A loader that is not added is destroyed at once */
    env = new_env(J2_PRESET_DEFAULT, NULL);
    CHECK(j2_env_add_loader(env, NULL, NULL, &state, destroy) == J2_EINVAL);
    CHECK(state.destroyed == 2);
    CHECK(j2_env_add_loader(NULL, NULL, load, &state, destroy) == J2_EINVAL);
    CHECK(state.destroyed == 3);
    CHECK(j2_env_add_loader(env, NULL, load, &state, NULL) == J2_OK);
    j2_env_free(env);
    CHECK(state.destroyed == 3);
    j2_source_set(NULL, "x", 1);
    j2_source_set_error(NULL, "x");
}

static void test_load_limits(void)
{
    j2_env* env = new_env(J2_PRESET_DEFAULT, "{\"limits\": {\"maxTemplateLoads\": 3, \"maxTemplateSize\": 100}}");
    char big[102];
    loader_state state = { 0, 0 };
    memset(big, 'x', 101);
    big[101] = 0;
    CHECK(j2_env_add_loader(env, NULL, load, &state, NULL) == J2_OK);
    add_template(env, "big", big);
    add_template(env, "a", "");
    add_template(env, "b", "");
    add_template(env, "many", "{% include 'good' %}{% include 'empty' %}{% include 'a' %}{% include 'b' %}");
    LOAD_FAILS(env, "big", J2_CODE_RESOURCE_LIMIT_EXCEEDED, "longer than 100 characters");
    LOAD_FAILS(env, "many", J2_CODE_RESOURCE_LIMIT_EXCEEDED, "");
    j2_env_free(env);
}

/* What a callback was called with, and what it answers */
typedef struct
{
    char args[2000];
    const char* json;
    const char* string;
    int is_safe;
    const char* error;
    int status;
    int calls;
    int destroyed;
} call_state;

static int answer(void* ud, const char* args_json, size_t len, j2_result* out)
{
    call_state* state = (call_state*)ud;
    ++state->calls;
    CHECK(strlen(args_json) == len);
    if (len < sizeof(state->args))
    {
        memcpy(state->args, args_json, len + 1);
    }
    if (state->json)
    {
        j2_result_set_json(out, state->json, strlen(state->json));
    }
    if (state->string)
    {
        j2_result_set_string(out, state->string, strlen(state->string), state->is_safe);
    }
    if (state->error)
    {
        j2_result_set_error(out, state->error);
    }
    return state->status;
}

static void destroy_call(void* ud)
{
    ++((call_state*)ud)->destroyed;
}

/* Renders with the function f, the filter g and the test h all `answer`. Checks the output, or a part of the
   message when `code` is not 0, and the arguments of the last call when `args` is not NULL */
static void check_call(const char* source, call_state* state, const char* args, const char* want, int code, int line)
{
    static const char json[] = "{\"n\": 1, \"s\": \"a\\\"\\\\\\n\\u0001\\u00e9\\ud83d\\ude00\", \"big\": 123456789012345678901234567890, \"m\": {\"b\": [1.0, 2.5, true, null], \"a\": {}}}";
    j2_env* env = new_env(J2_PRESET_DEFAULT, "{\"autoescape\": true, \"extensions\": {\"doStatement\": true}}");
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    j2_status status = J2_OK;
    check(j2_env_add_function(env, "f", answer, state, destroy_call) == J2_OK, source, line);
    check(j2_env_add_filter(env, "g", answer, state, destroy_call) == J2_OK, source, line);
    check(j2_env_add_test(env, "h", answer, state, destroy_call) == J2_OK, source, line);
    check(j2_template_from_string(env, source, strlen(source), NULL, &tmpl, NULL) == J2_OK, source, line);
    j2_env_free(env);
    check(state->destroyed == 0, "the template keeps the callbacks", line);
    status = j2_render_json(tmpl, json, strlen(json), &out, NULL, &err);
    if (code == 0)
    {
        check(status == J2_OK, j2_error_message(err), line);
        check_str(out, want, line);
    }
    else
    {
        check(status == J2_ERROR && j2_error_code(err) == code, j2_error_message(err), line);
        check(strstr(j2_error_message(err), want) != NULL, j2_error_message(err), line);
    }
    if (args)
    {
        check_str(state->args, args, line);
    }
    j2_string_free(out);
    j2_error_free(err);
    j2_template_free(tmpl);
    check(state->destroyed == 3, "each callback is destroyed once", line);
}

/* The arguments of `source`, which calls back once */
static void check_arguments(const char* source, const char* args, int line)
{
    call_state state;
    memset(&state, 0, sizeof(state));
    state.string = "";
    check_call(source, &state, args, "", 0, line);
    check(state.calls == 1, "one call", line);
}
#define ARGUMENTS(source, args) check_arguments(source, args, __LINE__)

/* A call that fails before it reaches the host */
static void check_no_call(const char* source, const char* want, int line)
{
    call_state state;
    memset(&state, 0, sizeof(state));
    check_call(source, &state, NULL, want, J2_CODE_TEMPLATE_RUNTIME_ERROR, line);
    check(state.calls == 0, "no call", line);
}
#define NO_CALL(source, want) check_no_call(source, want, __LINE__)

static void test_call_arguments(void)
{
    ARGUMENTS("{{ f() }}", "{\"args\":[],\"kwargs\":{}}");
    ARGUMENTS("{{ f(1, -2, 1.0, 1e300, true, none, x=n, y='z') }}", "{\"args\":[1,-2,1.0,1e+300,true,null],\"kwargs\":{\"x\":1,\"y\":\"z\"}}");
    ARGUMENTS("{{ f(s, 't'|safe) }}", "{\"args\":[\"a\\\"\\\\\\n\\u0001\303\251\360\237\230\200\",\"t\"],\"kwargs\":{}}");
    ARGUMENTS("{{ f(big, m) }}", "{\"args\":[123456789012345678901234567890,{\"b\":[1.0,2.5,true,null],\"a\":{}}],\"kwargs\":{}}");
    ARGUMENTS("{{ f([], (1, [2]), {'z': 1, 'a': {}}, range(3), missing) }}", "{\"args\":[[],[1,[2]],{\"z\":1,\"a\":{}},[0,1,2],null],\"kwargs\":{}}");
    ARGUMENTS("{{ f({1: 'a', 1.5: 'b', none: 'c', true: 'd'}) }}", "{\"args\":[{\"1\":\"d\",\"1.5\":\"b\",\"null\":\"c\"}],\"kwargs\":{}}");
    ARGUMENTS("{{ f(m.b|map('string')) }}", "{\"args\":[[\"1.0\",\"2.5\",\"True\",\"None\"]],\"kwargs\":{}}");
    ARGUMENTS("{{ f({'b': 1, 'a': missing}|dictsort, x={'c': 2}.items()) }}", "{\"args\":[[[\"a\",null],[\"b\",1]]],\"kwargs\":{\"x\":[[\"c\",2]]}}");
    ARGUMENTS("{% for p in {'a': 1}|dictsort %}{{ f(p) }}{% endfor %}", "{\"args\":[[\"a\",1]],\"kwargs\":{}}");
    ARGUMENTS("{{ 'v'|g(1, k=2) }}", "{\"args\":[\"v\",1],\"kwargs\":{\"k\":2}}");
    ARGUMENTS("{% if n is h(3) %}{% endif %}", "{\"args\":[1,3],\"kwargs\":{}}");
    ARGUMENTS("{{ f(*[1, 2], **{'a': 3}) }}", "{\"args\":[1,2],\"kwargs\":{\"a\":3}}");

    NO_CALL("{{ f(1e308 * 10) }}", "not JSON compliant");
    NO_CALL("{{ f(f) }}", "Object of type function is not JSON serializable");
    NO_CALL("{% macro m2() %}{% endmacro %}{{ f([m2]) }}", "not JSON serializable");
    NO_CALL("{{ f(namespace(a=1)) }}", "Object of type Namespace is not JSON serializable");
    NO_CALL("{{ f({(1, 2): 3}) }}", "keys must be str");
    NO_CALL("{% set l = [] %}{% do l.append(l) %}{{ f(l) }}", "contain themselves");
    NO_CALL("{% set l = [] %}{% set d = {'l': l} %}{% do l.append(d) %}{{ f(x=d) }}", "contain themselves");
    NO_CALL("{{ f('\377') }}", "not valid UTF-8");
}

/* The result, or the error, of a callback */
static void check_result(const char* source, const char* json, const char* string, int is_safe, const char* want, int line)
{
    call_state state;
    memset(&state, 0, sizeof(state));
    state.json = json;
    state.string = string;
    state.is_safe = is_safe;
    check_call(source, &state, NULL, want, 0, line);
}

static void test_call_results(void)
{
    call_state state;
    check_result("{{ f() }}", "{\"a\": [1, 2.0, null, true]}", NULL, 0, "{&#39;a&#39;: [1, 2.0, None, True]}", __LINE__);
    check_result("{{ f() + 1 }}", "41", NULL, 0, "42", __LINE__);
    check_result("{{ f() }}", "123456789012345678901234567890", NULL, 0, "123456789012345678901234567890", __LINE__);
    check_result("{{ f().a.b }}", "{\"a\": {\"b\": \"<\"}}", NULL, 0, "&lt;", __LINE__);
    check_result("{{ f() }}{{ 1|g }}", NULL, "<b>", 0, "&lt;b&gt;&lt;b&gt;", __LINE__);
    check_result("{{ f() }}{{ 1|g }}", NULL, "<b>", 1, "<b><b>", __LINE__);
    check_result("{{ f() }} {{ f() is none }}", NULL, NULL, 0, "None True", __LINE__);
    check_result("{{ 1 is h }} {{ 1 is not h }}", "[]", NULL, 0, "False True", __LINE__);
    check_result("{{ 1 is h }}", "[0]", NULL, 0, "True", __LINE__);
    /* The last result set */
    check_result("{{ f() }}", "1", "two", 0, "two", __LINE__);

    memset(&state, 0, sizeof(state));
    state.json = "[1, 2";
    check_call("{{ f() }}", &state, NULL, "cannot read the JSON of the function's result: ", J2_CODE_USER_CALLABLE_EXCEPTION, __LINE__);
    memset(&state, 0, sizeof(state));
    state.status = J2_ERROR;
    state.json = "1";
    check_call("a\n{{ f() }}", &state, NULL, "2:1: error: ", J2_CODE_USER_CALLABLE_EXCEPTION, __LINE__);
    memset(&state, 0, sizeof(state));
    state.status = -1;
    state.error = "no such user";
    check_call("{{ 1|g }}", &state, NULL, "no such user", J2_CODE_USER_CALLABLE_EXCEPTION, __LINE__);
}

static void test_call_limits(void)
{
    call_state state;
    j2_env* env = new_env(J2_PRESET_DEFAULT, NULL);
    static const char settings[] = "{\"limits\": {\"maxSequenceSize\": 50}}";
    static const char source[] = "{{ f(['0123456789'] * 10) }}";
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    memset(&state, 0, sizeof(state));
    /* The limit holds for callbacks added before it was set, for their arguments and for their results */
    CHECK(j2_env_add_function(env, "f", answer, &state, NULL) == J2_OK);
    CHECK(j2_env_configure_json(env, settings, strlen(settings), NULL) == J2_OK);
    CHECK(j2_template_from_string(env, source, strlen(source), NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json(tmpl, NULL, 0, &out, NULL, &err) == J2_ERROR);
    CHECK(j2_error_code(err) == J2_CODE_RESOURCE_LIMIT_EXCEEDED);
    CHECK_STR(j2_error_detail(err, 1), "maxSequenceSize");
    CHECK(state.calls == 0);
    j2_error_free(err);
    j2_template_free(tmpl);
    state.json = "\"0123456789012345678901234567890123456789012345678901234567890123456789\"";
    CHECK(j2_template_from_string(env, "{{ f() }}", 9, NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json(tmpl, NULL, 0, &out, NULL, &err) == J2_ERROR);
    CHECK(state.calls == 1 && strstr(j2_error_message(err), "String too long") != NULL);
    j2_error_free(err);
    /* A string result too, and with the limit the template was made with */
    state.string = "0123456789012345678901234567890123456789012345678901234567890123456789";
    CHECK(j2_env_configure_json(env, "{\"limits\": {\"maxSequenceSize\": 0}}", 34, NULL) == J2_OK);
    CHECK(j2_render_json(tmpl, NULL, 0, &out, NULL, &err) == J2_ERROR);
    CHECK_STR(j2_error_detail(err, 1), "maxSequenceSize");
    j2_error_free(err);
    j2_template_free(tmpl);
    CHECK(j2_template_from_string(env, "{{ f() }}", 9, NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json(tmpl, NULL, 0, &out, NULL, NULL) == J2_OK);
    CHECK_STR(out, state.string);
    j2_string_free(out);
    j2_template_free(tmpl);
    j2_env_free(env);
}

/* The arrays and objects that callbacks return count towards the render's memory */
static void test_call_memory(void)
{
    /* The last one is 4000 digits, of which 100 are over the limit */
    static char integer[4003];
    const char* results[3];
    static const char* const data[] = { "{\"n\": 1000}", "{\"n\": 1000}", "{\"n\": 100}" };
    static const char source[] = "{% set l = range(n)|map('f')|list %}{{ l|length }}";
    static const char settings[] = "{\"limits\": {\"maxRenderMemory\": 100000}}";
    call_state state;
    size_t i;
    memset(&state, 0, sizeof(state));
    memset(integer, '7', sizeof(integer) - 1);
    integer[0] = '[';
    integer[sizeof(integer) - 2] = ']';
    results[0] = "[1, 2, 3, 4, 5, 6, 7, 8]";
    results[1] = "{\"a\": 1, \"b\": [\"\", \"\"]}";
    results[2] = integer;
    for (i = 0; i < sizeof(results) / sizeof(results[0]); ++i)
    {
        j2_env* env = new_env(J2_PRESET_DEFAULT, settings);
        j2_template* tmpl = NULL;
        j2_error* err = NULL;
        char* out = NULL;
        state.json = results[i];
        CHECK(j2_env_add_filter(env, "f", answer, &state, NULL) == J2_OK);
        CHECK(j2_template_from_string(env, source, strlen(source), NULL, &tmpl, NULL) == J2_OK);
        CHECK(j2_render_json(tmpl, "{\"n\": 10}", 9, &out, NULL, NULL) == J2_OK);
        CHECK_STR(out, "10");
        j2_string_free(out);
        out = NULL;
        CHECK(j2_render_json(tmpl, data[i], strlen(data[i]), &out, NULL, &err) == J2_ERROR);
        CHECK(j2_error_code(err) == J2_CODE_RESOURCE_LIMIT_EXCEEDED);
        CHECK_STR(j2_error_detail(err, 1), "maxRenderMemory");
        j2_error_free(err);
        j2_template_free(tmpl);
        j2_env_free(env);
    }
}

/* The untrusted preset bounds what callbacks return and globals hold, with no settings of the host's */
static void test_preset_call_limits(void)
{
    static char json[2000003];
    call_state state;
    j2_env* env = new_env(J2_PRESET_UNTRUSTED, NULL);
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    memset(&state, 0, sizeof(state));
    memset(json, 'x', sizeof(json) - 1);
    json[0] = '"';
    json[sizeof(json) - 2] = '"';
    state.json = json;
    CHECK(j2_env_add_function(env, "f", answer, &state, NULL) == J2_OK);
    CHECK(j2_template_from_string(env, "{{ f()|length }}", 16, NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json(tmpl, NULL, 0, &out, NULL, &err) == J2_ERROR);
    CHECK(strstr(j2_error_message(err), "String too long") != NULL);
    j2_error_free(err);
    j2_template_free(tmpl);
    CHECK(j2_env_add_global_json(env, "g", json, sizeof(json) - 1, NULL) == J2_ERROR);
    j2_env_free(env);
}

/* A callback that renders another template of the same environment */
static int render_again(void* ud, const char* args_json, size_t len, j2_result* out)
{
    j2_template* tmpl = NULL;
    char* text = NULL;
    size_t text_len = 0;
    j2_status status = j2_env_load_template((j2_env*)ud, "inner", &tmpl, NULL);
    if (status == J2_OK)
    {
        status = j2_render_json(tmpl, args_json, len, &text, &text_len, NULL);
    }
    if (status == J2_OK)
    {
        j2_result_set_string(out, text, text_len, 1);
    }
    j2_string_free(text);
    j2_template_free(tmpl);
    return status;
}

static void test_globals(void)
{
    static const char source[] = "{{ render(1, k='<') }}|{{ site.name }}|{{ upper }}";
    call_state state;
    j2_env* env = new_env(J2_PRESET_UNTRUSTED, NULL);
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    add_template(env, "inner", "<i>{{ args[0] }}{{ kwargs.k }}{{ site.name }}</i>");
    CHECK(j2_env_add_function(env, "render", render_again, env, NULL) == J2_OK);
    CHECK(j2_env_add_global_json(env, "site", "{\"name\": \"A&B\"}", 15, NULL) == J2_OK);
    CHECK(j2_env_add_global_json(env, "upper", "18446744073709551615", 20, NULL) == J2_OK);
    CHECK(j2_template_from_string(env, source, strlen(source), NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json(tmpl, NULL, 0, &out, NULL, NULL) == J2_OK);
    CHECK_STR(out, "<i>1&lt;A&amp;B</i>|A&amp;B|18446744073709551615");
    j2_string_free(out);
    j2_template_free(tmpl);

    CHECK(j2_env_add_global_json(env, "bad", "{", 1, &err) == J2_ERROR);
    CHECK(j2_error_code(err) == J2_CODE_DATA_READ_ERROR);
    j2_error_free(err);
    CHECK(j2_env_add_global_json(NULL, "a", "1", 1, NULL) == J2_EINVAL);
    CHECK(j2_env_add_global_json(env, NULL, "1", 1, NULL) == J2_EINVAL);
    CHECK(j2_env_add_global_json(env, "a", NULL, 0, NULL) == J2_EINVAL);

    memset(&state, 0, sizeof(state));
    CHECK(j2_env_add_function(NULL, "f", answer, &state, destroy_call) == J2_EINVAL);
    CHECK(j2_env_add_filter(env, NULL, answer, &state, destroy_call) == J2_EINVAL);
    CHECK(j2_env_add_test(env, "f", NULL, &state, destroy_call) == J2_EINVAL);
    CHECK(state.destroyed == 3);
    /* One of the same name replaces the first */
    CHECK(j2_env_add_filter(env, "f", answer, &state, destroy_call) == J2_OK);
    CHECK(j2_env_add_filter(env, "f", answer, &state, NULL) == J2_OK);
    CHECK(state.destroyed == 3);
    j2_result_set_json(NULL, "1", 1);
    j2_result_set_string(NULL, "1", 1, 0);
    j2_result_set_error(NULL, "1");
    j2_env_free(env);
    CHECK(state.destroyed == 4);
}

typedef struct
{
    char text[5000];
    size_t len;
    int calls;
    int stop_at;
} written;

static int write_chunk(void* ud, const char* chunk, size_t len)
{
    written* to = (written*)ud;
    ++to->calls;
    CHECK(len > 0 && to->len + len < sizeof(to->text));
    if (to->calls == to->stop_at)
    {
        return 1;
    }
    memcpy(to->text + to->len, chunk, len);
    to->len += len;
    to->text[to->len] = 0;
    return J2_OK;
}

static void test_render_to(void)
{
    static const char source[] = "{% for i in range(n) %}{{ i }},{% endfor %}{{ s }}";
    static const char json[] = "{\"n\": 1000, \"s\": \"end\"}";
    static const char failing[] = "{% for i in range(500) %}{{ i }},{% endfor %}{{ a.b.c }}";
    static const char output_limit[] = "{\"limits\": {\"maxOutputSize\": 1000}}";
    written to;
    j2_env* env = new_env(J2_PRESET_DEFAULT, NULL);
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    size_t out_len = 0;
    memset(&to, 0, sizeof(to));
    CHECK(j2_template_from_string(env, source, strlen(source), NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json(tmpl, json, strlen(json), &out, &out_len, NULL) == J2_OK);
    CHECK(j2_render_json_to(tmpl, json, strlen(json), write_chunk, &to, &err) == J2_OK);
    CHECK(err == NULL);
    CHECK(to.calls > 1 && to.len == out_len);
    CHECK_STR(to.text, out);
    j2_string_free(out);

    /* The host stops the render */
    memset(&to, 0, sizeof(to));
    to.stop_at = 2;
    CHECK(j2_render_json_to(tmpl, json, strlen(json), write_chunk, &to, &err) == J2_ERROR);
    CHECK(to.calls == 2 && to.len > 0);
    CHECK(j2_error_code(err) == J2_CODE_USER_CALLABLE_EXCEPTION);
    CHECK(strstr(j2_error_message(err), "the write callback stopped the render") != NULL);
    j2_error_free(err);

    /* Data that cannot be read writes nothing */
    memset(&to, 0, sizeof(to));
    CHECK(j2_render_json_to(tmpl, "[", 1, write_chunk, &to, &err) == J2_ERROR);
    CHECK(to.calls == 0 && j2_error_code(err) == J2_CODE_DATA_READ_ERROR);
    j2_error_free(err);
    CHECK(j2_render_json_to(NULL, NULL, 0, write_chunk, &to, NULL) == J2_EINVAL);
    CHECK(j2_render_json_to(tmpl, NULL, 1, write_chunk, &to, NULL) == J2_EINVAL);
    CHECK(j2_render_json_to(tmpl, NULL, 0, NULL, &to, NULL) == J2_EINVAL);
    j2_template_free(tmpl);

    /* What was written before an error stays */
    CHECK(j2_template_from_string(env, failing, strlen(failing), NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json_to(tmpl, NULL, 0, write_chunk, &to, &err) == J2_ERROR);
    CHECK(to.len > 0 && strncmp(to.text, "0,1,2,", 6) == 0);
    CHECK(j2_error_code(err) == J2_CODE_UNDEFINED_ERROR);
    j2_error_free(err);
    j2_template_free(tmpl);

    /* The output limit holds */
    memset(&to, 0, sizeof(to));
    CHECK(j2_env_configure_json(env, output_limit, strlen(output_limit), NULL) == J2_OK);
    CHECK(j2_template_from_string(env, source, strlen(source), NULL, &tmpl, NULL) == J2_OK);
    CHECK(j2_render_json_to(tmpl, json, strlen(json), write_chunk, &to, &err) == J2_ERROR);
    CHECK(j2_error_code(err) == J2_CODE_RESOURCE_LIMIT_EXCEEDED);
    CHECK(to.len < 1600);
    j2_error_free(err);
    j2_template_free(tmpl);
    j2_env_free(env);
}

#if defined(__linux__)
/* What one thread renders: `source` with the data `json`, after `used` KiB of its stack are taken */
typedef struct
{
    j2_env* env;
    const char* source;
    const char* json;
    size_t used;
    char* volatile taken;
    int code;
} stack_job;

static void render_deep(stack_job* job, size_t used)
{
    j2_template* tmpl = NULL;
    j2_error* err = NULL;
    char* out = NULL;
    size_t out_len = 0;
    if (used > 0)
    {
        /* Its address escapes, so that the compiler keeps all of it */
        char taken[1024];
        job->taken = taken;
        render_deep(job, used - 1);
        job->taken = NULL;
        return;
    }
    if (j2_template_from_string(job->env, job->source, strlen(job->source), NULL, &tmpl, &err) == J2_OK)
    {
        j2_render_json(tmpl, job->json, strlen(job->json), &out, &out_len, &err);
    }
    job->code = j2_error_code(err);
    j2_string_free(out);
    j2_error_free(err);
    j2_template_free(tmpl);
}

static void* render_on_thread(void* arg)
{
    stack_job* job = (stack_job*)arg;
    render_deep(job, job->used);
    return NULL;
}

static int render_with_stack(j2_env* env, const char* source, const char* json, size_t used)
{
    stack_job job;
    pthread_attr_t attr;
    pthread_t thread;
    job.env = env;
    job.source = source;
    job.json = json;
    job.used = used;
    job.taken = NULL;
    job.code = -1;
    CHECK(pthread_attr_init(&attr) == 0);
    CHECK(pthread_attr_setstacksize(&attr, (size_t)J2_TEST_STACK_KIB * 1024) == 0);
    CHECK(pthread_create(&thread, &attr, render_on_thread, &job) == 0);
    CHECK(pthread_join(thread, NULL) == 0);
    pthread_attr_destroy(&attr);
    return job.code;
}

/* Reading and writing JSON recurse. On the smallest stack the header allows, however much of it is in use, they
   succeed or fail with an error, and where a flat value still fits a deep one fails */
static void test_small_stacks(void)
{
    enum
    {
        LEVELS = 120
    };
    static const char* const opening[] = { "[", "{\"a\":" };
    static const char* const middle[] = { "", "1" };
    static const char* const closing[] = { "]", "}" };
    call_state state;
    size_t i;
    size_t used;
    memset(&state, 0, sizeof(state));
    for (i = 0; i < 2; ++i)
    {
        char value[LEVELS * 6 + 2];
        char data[LEVELS * 6 + 16];
        size_t k;
        int read_stopped = 0;
        int write_stopped = 0;
        j2_env* env = NULL;
        value[0] = '\0';
        for (k = 0; k < LEVELS; ++k)
        {
            strcat(value, opening[i]);
        }
        strcat(value, middle[i]);
        for (k = 0; k < LEVELS; ++k)
        {
            strcat(value, closing[i]);
        }
        strcpy(data, "{\"d\": ");
        strcat(data, value);
        strcat(data, "}");
        CHECK(j2_env_new(J2_PRESET_DEFAULT, &env) == J2_OK);
        CHECK(j2_env_add_function(env, "answer", answer, &state, NULL) == J2_OK);
        CHECK(j2_env_add_global_json(env, "g", value, strlen(value), NULL) == J2_OK);
        for (used = 0; used < J2_TEST_STACK_KIB / 2; ++used)
        {
            const int read = render_with_stack(env, "{{ 1 }}", data, used);
            const int flat = render_with_stack(env, "{{ answer(1) }}", "{}", used);
            const int deep = render_with_stack(env, "{{ answer(g) }}", "{}", used);
            CHECK(read != -1 && flat != -1 && deep != -1);
            CHECK(used != 0 || flat == 0);
            read_stopped += read == J2_CODE_DATA_READ_ERROR ? 1 : 0;
            write_stopped += flat == 0 && deep == J2_CODE_RECURSION_LIMIT_EXCEEDED ? 1 : 0;
            /* And a result to read */
            state.json = value;
            CHECK(render_with_stack(env, "{{ answer(g)|length }}", "{}", used) != -1);
            state.json = NULL;
        }
#ifdef J2_TEST_SANITIZED
        /* ASan keeps the writer's locals off the stack, and TSan gives the thread a larger one */
        (void)read_stopped;
        (void)write_stopped;
#else
        CHECK(read_stopped > 0);
        CHECK(write_stopped > 0);
#endif
        j2_env_free(env);
    }
}

/* Many threads use one environment and one template, as the header allows: TSan checks what they share */
enum
{
    THREADS = 8,
    ROUNDS = 40
};

typedef struct
{
    j2_env* env;
    const j2_template* tmpl;
    int number;
    int failed;
} thread_job;

/* Answers with its arguments. It has no state, as several threads call it */
static int echo(void* ud, const char* args_json, size_t len, j2_result* out)
{
    (void)ud;
    j2_result_set_json(out, args_json, len);
    return J2_OK;
}

static int load_shared(void* ud, const char* name, size_t name_len, j2_source* out)
{
    static const char source[] = "<{{ n }}>";
    (void)ud;
    if (name_len != 6 || strcmp(name, "shared") != 0)
    {
        return J2_NOT_FOUND;
    }
    j2_source_set(out, source, strlen(source));
    return J2_FOUND;
}

static void* use_environment(void* arg)
{
    thread_job* job = (thread_job*)arg;
    char name[2] = "a";
    char data[16] = "{\"n\": 0}";
    char want[] = "0<0>";
    int i;
    name[0] = (char)('a' + job->number);
    data[6] = (char)('0' + job->number);
    want[0] = data[6];
    want[2] = data[6];
    for (i = 0; i < ROUNDS; ++i)
    {
        j2_template* mine = NULL;
        j2_template* absent = NULL;
        j2_error* err = NULL;
        char* out = NULL;
        if (j2_render_json(job->tmpl, data, strlen(data), &out, NULL, NULL) != J2_OK || strcmp(out, want) != 0)
        {
            ++job->failed;
        }
        j2_string_free(out);
        out = NULL;
        /* Adding is allowed at any time, also under a name that another thread uses */
        if (j2_env_add_template(job->env, name, "{{ echo(g).args[0] }}", 21) != J2_OK || j2_env_add_template(job->env, "all", "x", 1) != J2_OK
            || j2_env_add_global_json(job->env, "g", "[1]", 3, NULL) != J2_OK || j2_env_add_filter(job->env, name, echo, NULL, NULL) != J2_OK
            || j2_env_load_template(job->env, name, &mine, NULL) != J2_OK || j2_render_json(mine, NULL, 0, &out, NULL, NULL) != J2_OK
            || strcmp(out, "[1]") != 0 || j2_env_load_template(job->env, "absent", &absent, &err) != J2_ERROR)
        {
            ++job->failed;
        }
        j2_string_free(out);
        j2_error_free(err);
        j2_template_free(mine);
    }
    return NULL;
}

static void test_threads(void)
{
    static const char source[] = "{{ echo(n).args[0] }}{% include 'shared' %}";
    pthread_t threads[THREADS];
    thread_job jobs[THREADS];
    j2_env* env = NULL;
    j2_template* tmpl = NULL;
    int i;
    CHECK(j2_env_new(J2_PRESET_DEFAULT, &env) == J2_OK);
    CHECK(j2_env_add_loader(env, NULL, load_shared, NULL, NULL) == J2_OK);
    CHECK(j2_env_add_function(env, "echo", echo, NULL, NULL) == J2_OK);
    CHECK(j2_template_from_string(env, source, strlen(source), NULL, &tmpl, NULL) == J2_OK);
    for (i = 0; i < THREADS; ++i)
    {
        jobs[i].env = env;
        jobs[i].tmpl = tmpl;
        jobs[i].number = i;
        jobs[i].failed = 0;
        CHECK(pthread_create(&threads[i], NULL, use_environment, &jobs[i]) == 0);
    }
    for (i = 0; i < THREADS; ++i)
    {
        CHECK(pthread_join(threads[i], NULL) == 0);
        CHECK(jobs[i].failed == 0);
    }
    j2_template_free(tmpl);
    j2_env_free(env);
}
#endif

int main(void)
{
#if defined(__linux__)
    test_small_stacks();
    test_threads();
#endif
    test_version();
    test_constants();
    test_render();
    test_embedded_nul();
    test_errors();
    test_details();
    test_names_from_data();
    test_hostile_names();
    test_bad_data();
    test_presets();
    test_settings();
    test_settings_order();
    test_misuse();
    test_exact_integers();
    test_templates_in_memory();
    test_directory();
    test_loader();
    test_load_limits();
    test_call_arguments();
    test_call_results();
    test_call_limits();
    test_call_memory();
    test_preset_call_limits();
    test_globals();
    test_render_to();
    if (failures != 0)
    {
        fprintf(stderr, "%d checks failed\n", failures);
        return 1;
    }
    printf("C API checks passed\n");
    return 0;
}
