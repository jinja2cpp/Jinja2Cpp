---
status: done
pr: https://github.com/jinja2cpp/Jinja2Cpp/pull/1162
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

## Done (batch 29 P)

- An items/keys/values walk over a host mapping reads the entries it took at the start until the template writes to the
  mapping; the copy the mapping then adopts is walked live from the entry the walk stands at, found again by its key
  (`DictViewEnumerator::GoLive`). The walk keeps each host entry's key for it (a copy of the key, about 50 Ir an item
  on `minijinja_map_items`).
- `for k in hd` over a host mapping walks a keys view, as a template dict's does, so it fails once the dict changed
  size. A mappingproxy walks its dict live too: `operators.mapping_proxy_loop_grow` (a 0545 line) matches as well.
- Both 0688 lines and the mappingproxy line left the allow-lists, and the module's two `match` lines for them. New
  cases: `statements.for_host_dict_items_pair_value_changed`, `..._keys_replaced`, `..._current_replaced`,
  `for_host_dict_keys_view_grows`.
- A host mapping that cannot calculate its size (`GetSize` gives the largest `size_t`) is checked against the entries
  the walk took once the template copies it, and gives `loop` no length of its own (`ForLoopHostDictTest.SizeNotCalculable`).
- A host dict now follows the template dict's rule for keys erased and added again, including one difference from Python
  that template dicts already had: popping and re-adding the current key and another key in one pass fails with "keys
  changed" where CPython, which compacts its entry table, can finish the walk.
