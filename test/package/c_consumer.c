/* Built by check_package.cmake against the installed C API (docs/tasks/0618) */
#include <jinja2cpp/c/jinja2cpp_c.h>

#include <stdio.h>
#include <string.h>

int main(void)
{
    static const char source[] = "Hello {{ name }}!";
    static const char data[] = "{\"name\": \"C\"}";
    j2_env* env = NULL;
    j2_template* tmpl = NULL;
    char* out = NULL;
    int ok = j2_abi_version() == J2_ABI_VERSION && j2_env_new(J2_PRESET_UNTRUSTED, &env) == J2_OK
             && j2_template_from_string(env, source, strlen(source), NULL, &tmpl, NULL) == J2_OK
             && j2_render_json(tmpl, data, strlen(data), &out, NULL, NULL) == J2_OK && strcmp(out, "Hello C!") == 0;
    printf("%s\n", ok ? out : "failed");
    j2_string_free(out);
    j2_template_free(tmpl);
    j2_env_free(env);
    return ok ? 0 : 1;
}
