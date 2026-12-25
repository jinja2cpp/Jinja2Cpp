---
status: open
priority: low
area: parity
depends: []
touches: [src/internal_value.cpp#DictViewEnumerator, src/internal_value.cpp#ConvertToLoopList]
shares: [test/parity/cases/statements.py, test/parity/divergences/statements.txt]
---
# A walk over a host's dict does not see the template's changes to it

**Problem.** Found by the batch 28 P verifier (0673), on master before it. A template that changes a dict from the
host changes a copy it makes (copy on write). A walk over a template's own dict reads it live (0538), but a walk over a
host's dict reads its entries when it starts:
- `{% for k in hd %}{% do hd.update({'c': 3}) %}{{ k }};{% endfor %}` renders `a;b;`; Python raises "dictionary changed
  size during iteration" (`ConvertToLoopList` converts a host map to a list, which has no size check). The same loop
  over `hd.items()` does raise.
- `{% for p in hd.items() %}{% do hd.update({'b': 7}) %}{{ p }};{% endfor %}` gives `('b', 2)`; Python `('b', 7)`
  (DictViewEnumerator keeps the entries it read at the start).

Pinned by `statements.for_host_dict_changed_during_walk` and `statements.for_host_dict_items_value_changed`.

**Approach.** Once the host's dict has its template copy (the view's mapping reports OwnDict), switch the walk to the
live path from the entry it stands at, by key; give the plain `for k in hd` loop over a host map the same keys view
that a template dict gets. Keep the no-copy walk for a host dict the template never writes (0673's speed).

**Done when.** Both divergence lines are gone and `Render/minijinja_map_items` keeps its count.
