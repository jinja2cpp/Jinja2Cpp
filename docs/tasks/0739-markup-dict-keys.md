---
status: open
priority: low
area: parity
depends: []
touches: [src/template_dict.h, src/internal_value.cpp#MakeDictKey]
shares: [test/parity/divergences/autoescape.txt]
---
# A Markup used as a dict key comes back as a plain string

**Problem.** Found while doing 0720. A dict the template builds keeps the text of a string key and not that it is a
Markup, so under autoescape a key marked safe is escaped when it is printed, and `repr` shows `'x'`:

```jinja
{% for k in {('<b>'|safe): 1} %}{{ k }}{% endfor %}
```

Jinja2 prints `<b>`, Jinja2C++ `&lt;b&gt;`. 0051 left it so because the keys were `std::string`; a dict has kept the
keys that are not strings beside their tokens since (`TemplateDict::KeyOf`), and a Markup could go the same way. It
must stay equal to the plain string with its text (`{m: 1}['x']`, `'x' in d`), and a second store under an equal key
keeps the first key, as in Python. The TypeError of `dictsort` over such keys names them 'str' for the same reason.
The result errs on the safe side: text is escaped twice, never let through.

**Done when.** `autoescape.markup_dict_key` matches Python and its line leaves `test/parity/divergences/autoescape.txt`;
`Render/dict_ops` is flat.
