# Conference talk proposals

Drafts, not submitted. Deadlines read on 2026-12-28.

| Conference | Deadline | Dates | Note |
|---|---|---|---|
| [C++Now 2027](https://cppnow.org/announcements/2026/11/2027-call-for-submissions/) | **2027-02-01** | 2027-05-17 to 21, Aspen, on site | the nearest one |
| [CppCon 2027](https://cppcon.org/category/call/) | not announced (2026: 05-17) | | lightning talks have their own call |
| [Meeting C++ 2027](https://meetingcpp.com/mcpp/submittalk/) | not announced (2026: 06-04) | | |

## A. Behaving like another implementation (45 or 90 minutes)

**Title:** Same output as Python: differential testing of a C++ reimplementation

A C++ library that promises to behave like a Python one cannot be specified by hand. This talk shows
how Jinja2C++ uses Python Jinja2 as an executable specification: a corpus both engines render, an
allow-list of known differences that only shrinks, fuzzing that compares the two, and the places
where C++ should not copy Python (shared mutable objects, unbounded integers). The audience leaves
with a method for any port or rewrite.

Outline: the problem; the oracle; the corpus and its allow-list; differential fuzzing; deliberate
differences; what it still misses.

## B. Lifetimes in an interpreter (45 minutes)

**Title:** Views that outlive their owners: lifetime bugs in a C++17 template engine

Borrowing instead of copying is where an interpreter gets its speed and most of its memory bugs.
Cases from Jinja2C++: lazy generators, closures kept past a loop, reflected host values. What found
them (sanitizers, fuzzing, a TLA+ model of the cycle collector), what each cost in performance, and
what we would design differently.

## C. Lightning talk (5 minutes)

**Title:** 300 times faster to load, 6 MiB larger: what a template engine costs

One slide of the speed table, one of the footprint table, one on why both are true.
