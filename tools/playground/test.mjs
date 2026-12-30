// Runs the built module under Node (docs/tasks/0244): node tools/playground/test.mjs <build dir>
// The first two cases are the examples of the website's getting-started page.
import { createRequire } from 'node:module';
import { resolve } from 'node:path';
import assert from 'node:assert/strict';

const require = createRequire(import.meta.url);
const create = require(resolve(process.argv[2] ?? 'build-playground', 'jinja2cpp_playground.js'));
const module = await create();
const render = (request) => JSON.parse(module.ccall('jinja2cpp_playground_render', 'string', ['string'], [
    typeof request === 'string' ? request : JSON.stringify(request)]));

const cases = [
    ['getting started: first template',
        { template: 'Hello, {{ name }}! You have {{ messages|length }} new messages.',
          context: { name: 'Ann', messages: ['Hi', 'Lunch?', 'Build is green'] } },
        'Hello, Ann! You have 3 new messages.'],
    ['getting started: templates in files',
        { template: "{% extends 'layout.html' %}{% block title %}{{ title|upper }}{% endblock %}",
          context: { title: 'Hello' },
          templates: { 'layout.html': '<title>{% block title %}{% endblock %}</title>' } },
        '<title>HELLO</title>'],
    ['dicts keep the order of the JSON text',
        '{"template":"{{ d }} {% for k in d %}{{ k }}{% endfor %}","context":{"d":{"b":1,"a":{"z":2,"c":3}}}}',
        "{'b': 1, 'a': {'z': 2, 'c': 3}} ba"],
    ['text is characters, not bytes', { template: '{{ s|length }} {{ s[1] }} {{ s|upper }}', context: { s: 'né€' } }, '3 é NÉ€'],
    ['big integers', { template: '{{ 2**100 }}' }, '1267650600228229401496703205376'],
    // The request is text: JSON.stringify would round the numbers before the module sees them
    ['integers beyond 64 bits of the context stay integers',
        '{"template":"{{ x }} {{ y }} {{ x + 1 }} {{ x is integer }} {{ 1.5 }} {{ z }}",'
            + '"context":{"x":123456789012345678901234567890,"y":-9223372036854775809,"z":1e3}}',
        '123456789012345678901234567890 -9223372036854775809 123456789012345678901234567891 True 1.5 1000.0'],
    ['autoescape', { template: '{{ x }}', context: { x: '<b>' }, options: { autoescape: true } }, '&lt;b&gt;'],
    ['trim_blocks and lstrip_blocks',
        { template: '  {% if true %}\nyes\n  {% endif %}\n', options: { trimBlocks: true, lstripBlocks: true } }, 'yes\n'],
];

let failed = 0;
const check = (name, body) => {
    try {
        body();
        console.log(`ok   ${name}`);
    } catch (e) {
        failed += 1;
        console.log(`FAIL ${name}\n${e.message}`);
    }
};

for (const [name, request, expected] of cases) {
    check(name, () => assert.deepEqual(render(request), { ok: true, output: expected }));
}

const errors = [
    ['a syntax error names its place', { template: 'a\n{% if %}' }, /<template>:2:/],
    ['strict undefined', { template: '{{ nope }}', options: { strictUndefined: true } }, /nope/],
    ['the context must be an object', { template: '', context: [1] }, /JSON object/],
    ['a request that is not JSON', 'nope', /parse/],
    ['deep recursion is an error, not a crash', { template: '{% macro f(n) %}{{ f(n + 1) }}{% endmacro %}{{ f(0) }}' }, /recursion/i],
    ['deep brackets are an error, not a crash', { template: `{{ ${'('.repeat(100000)}1${')'.repeat(100000)} }}` }, /./],
    ['output is bounded', { template: "{% for i in range(100000) %}{{ 'x' * 100 }}{% endfor %}" }, /than its output limit allows/],
    // Each string is within the other limits; the list that keeps them all is not
    ['memory is bounded', { template: "{% set ns = namespace(l=[]) %}{% for i in range(200) %}{% set ns.l = ns.l + ['x' * 1000000] %}{% endfor %}" }, /values would take \d+ bytes/],
];
for (const [name, request, message] of errors) {
    check(name, () => {
        const result = render(request);
        assert.equal(result.ok, false, JSON.stringify(result).slice(0, 200));
        assert.match(result.error, message);
    });
}

check('the module still works after the failures', () => assert.deepEqual(render({ template: '{{ 1 + 1 }}' }), { ok: true, output: '2' }));
process.exit(failed ? 1 : 0);
