# AGENTS.md

Guidance for AI coding agents working on **TempleDB**. Read this before changing code, docs or tests.

## 1. Project overview

TempleDB is a university project by the group **Terry**. It is an **embedded, single-file database** meant as an alternative to SQLite, with a **GraphQL-based query language (TempleQL)** instead of SQL.

- Implementation language: **C/C++**
- Storage: a single **`.tbd`** file, B-tree based storage engine
- Target platform: **Linux** (embedded boards such as Raspberry Pi, routers, IoT sensors, industrial controllers; also mobile and desktop apps)
- No separate server process to configure (SQLite-like deployment model)
- Comparable products (for context only): SQLite, DuckDB (analytics, bigger), LMDB (key-value, no query language), RocksDB (LSM, many files, heavy)

### Project goals (priority guides every design decision)

1. **Self-contained**: the whole database lives in one `.tbd` file.
2. **Small**: minimal disk usage, small executable/library.
3. **Memory-light**: low RAM use when serving requests.
4. **Linux-focused**.
5. **Easy to use**: GraphQL-style syntax, extended with DDL.

> When in doubt, choose the smaller, simpler, lower-memory solution.

## 2. Source documents

| Document | Content |
|---|---|
| `Query_language_specification` (TempleQL spec) | Authoritative definition of the language: lexical rules, types, DDL, queries, DML, introspection, results/errors, EBNF grammar |
| `TempleDB_Docs` | Introduction, motivation, use cases, goals, similar products |
| *Storage engine specification* | **Not provided yet.** Referenced by the spec for max `String` length and max rows per bulk insert. Do not invent these values; leave them as named constants/config and mark with `TODO(storage-spec)` |

The TempleQL spec is the source of truth for language behaviour. If code and spec disagree, flag it rather than silently picking one.

## 3. Design principles for TempleQL (must be preserved)

- **Small**: the parser must stay small and fast.
- **Keyword-first**: every statement starts with `create alter drop get insert update delete list describe`.
- **Atomic statements**: a statement is applied fully or not at all (including bulk inserts, cascading deletes, multi-action `alter`). **No multi-statement transactions.**
- **Explicit types**: no implicit conversions, except `Int` literal → `Float` field.
- **Cheap to implement**: every feature must be a **single pass over matching rows** or a simple extension of the B-tree storage. **No query planner.**
- **Grammar is LL(1)**: recursive descent, no backtracking. Do not add syntax that requires lookahead beyond one token.

### Out of scope for version 1 (do not implement unless asked)

Transactions, explicit joins, reverse relations, `group by`, `distinct`, field aliases, views, query parameters, explicit indexes, fragments, directives, subscriptions.

(Reverse relations, e.g. `posts: Post.author { ... }`, are listed under "to consider" in spec section 10. It is a proposal only, not part of v1.)

## 4. TempleQL quick reference

### 4.1 Lexical rules

- UTF-8; whitespace and **commas** are ignored; comments start with `#`.
- Identifier: `[A-Za-z_][A-Za-z0-9_]*`, max 64 chars, case-sensitive. Convention: types `PascalCase`, fields `camelCase`.
- Optional `;` between statements.
- **Reserved words** (cannot be type/field names):
  `create alter drop type add rename to get insert update delete list types describe where order limit offset count sum avg min max asc desc and or not eq ne gt gte lt lte in like ilike inc now datetime true false null Int Float String Bool DateTime`

### 4.2 Types

| Type | Notes |
|---|---|
| `Int` | signed 64-bit |
| `Float` | IEEE 754 double |
| `String` | UTF-8; escapes `\"` `\\` `\n` `\t`; max length from storage spec |
| `Bool` | `true` / `false` |
| `DateTime` | UTC, second precision, stored as signed 64-bit Unix timestamp (plain int on disk). Literal `datetime("YYYY-MM-DDTHH:MM:SSZ")` only (no zones, no fractions) or `now`. Plain strings are **not** accepted. Returned as ISO 8601 string. Operators: `eq ne gt gte lt lte in`; aggregates: `min max`; allowed in `order` |
| `TypeName` | many-to-one relation, stored as target's primary key |

- Any field may be `null` unless declared `!`.
- `now` = statement start time; the same value for all uses within one statement.
- Wrong literal type → `TYPE_MISMATCH`. Invalid date → `INVALID_ARGUMENT`.

### 4.3 DDL

```
create type Person { id: Int! @primary  name: String! @unique  age: Int }
create type Post   { id: Int! @primary  title: String!  author: Person! @cascade
                     published: Bool @default(false)  created: DateTime! @default(now) }
alter type Person { add email: String }
alter type Person { drop age }
alter type Person { rename name to fullName }
drop type Post
```

Modifiers: `!` (NOT NULL), `@primary` (exactly one per type, `Int`, auto-assigned next unused number if omitted on insert), `@unique` (many nulls allowed), `@default(value)` (`@default(now)` only for `DateTime`), `@cascade` (relation fields only).

Rules worth remembering:
- Relation target type must already exist (a type may reference itself).
- `alter`: multiple actions are applied all-or-nothing. `add` of a NOT NULL field requires `@default`; `@primary`/`@unique` not allowed in `add`; a NOT NULL relation cannot be added; the primary key cannot be dropped (but can be renamed).
- `drop type` is rejected with `CONSTRAINT` if any other type has a relation to it (even with `@cascade`).

### 4.4 Queries (`get`)

```
get Type [(where: {...} order: {...} limit: N offset: N)] { selection }
```

- Arguments optional, any order; `offset` without `limit` is allowed. Default order: primary key ascending.
- Relation fields need a nested selection; scalar fields must not have one. A null relation yields `null`.
- **Aggregates**: `count`, `sum(f)`, `avg(f)`, `min(f)`, `max(f)`. A selection is either rows **or** aggregates, never mixed. Aggregates cannot be combined with `order`/`limit`/`offset` (`where` is allowed). Only scalar fields of the queried type. Single pass, constant memory. No `group by`.
  - `sum`: Int/Float, empty set → `0`; overflow → `INVALID_ARGUMENT`.
  - `avg`: Int/Float → Float, empty → `null`.
  - `min`/`max`: Int/Float/String/DateTime, empty → `null`.
  - `count` counts rows (including rows with nulls); other aggregates skip nulls.
  - Same aggregate on the same field twice → `INVALID_ARGUMENT`.
- **`where`**: field → value (shorthand for `eq`) or operator object; several keys = AND; logical keys `and` (array), `or` (array), `not` (object); relation filter `{author: {name: "Ala"}}` or by PK `{author: 1}`.
  - Operators: `eq ne gt gte lt lte in like ilike`.
  - `gt/gte/lt/lte`: Int, Float, String (bytewise), DateTime. `like`/`ilike`: String only (`%` any sequence, `_` one char). `ilike` folds **ASCII letters only** (no Unicode tables).
  - Null: `eq: null` matches nulls, `ne: null` matches non-nulls; every other operator never matches null.
- **`order`**: scalar fields of the queried type, `asc`/`desc`, key order = priority. Nulls first in `asc`, last in `desc`.

### 4.5 Data modification

```
insert Person { name: "Ala", age: 20 }
insert Reading [ { sensor: 3, value: 21.5, at: now }  { sensor: 4, value: 48 } ]
update Person(where: {id: 1}) { age: 21 }
update Counter(where: {id: 1}) { value: {inc: 1} }
delete Person(where: {id: 1})
```

- `insert`: omitted fields get default or null; missing NOT NULL without default → `CONSTRAINT`. Bulk insert is **atomic**, error message includes the 0-based failing row index, `@unique` is also checked between rows in the same bulk; empty array → `INVALID_ARGUMENT`.
- `update`: `where` **required** (`where: {}` = all rows, must be explicit). Primary key cannot be changed. All-or-nothing on constraint violation. `field: {inc: n}`: Int+Int, Float+Int/Float, DateTime+Int seconds; null stays null; other types → `TYPE_MISMATCH`; Int overflow → `INVALID_ARGUMENT`.
- `delete`: `where` **required**. Referenced by a non-`@cascade` relation → whole delete rejected (`CONSTRAINT`). `@cascade` deletes referencing rows recursively; whole cascade is atomic; each row deleted at most once, so cycles terminate.

### 4.6 Introspection

```
list types            -> {"data": ["Person", "Post"]}     # creation order
describe type Post    -> {"data": {"name": ..., "fields": [ {name,type,notNull,primary,unique,default,cascade}, ... ]}}
```

Fields in declaration order; default `now` is returned as the string `"now"`.

### 4.7 Results and errors

Every statement returns **one JSON object**.

| Statement | Result |
|---|---|
| `get` | `{"data": [ {...}, ... ]}` (fields in selection order, relations nested) |
| `get` aggregate | `{"data": {"count": 42, "avg": {"age": 31.5}}}` (grouped by function name, then field) |
| `insert` single / bulk | `{"data": {"id": 5}}` / `{"data": {"ids": [5, 6, 7]}}` |
| `update` | `{"affected": 3}` |
| `delete` | `{"affected": 1, "cascaded": 4}` |
| DDL | `{"ok": true}` |

Errors: `{"error": {"code": "...", "message": "...", "line": N, "col": N}}`

Codes: `SYNTAX`, `UNKNOWN_TYPE`, `UNKNOWN_FIELD`, `TYPE_MISMATCH`, `CONSTRAINT`, `ALREADY_EXISTS`, `INVALID_ARGUMENT`, `IO`.

Multiple statements in one input run in order, each yields its own result, and **execution stops at the first error**.

## 5. Grammar and parser notes

The full EBNF is in spec section 9; keep it and the parser in sync. Key points:

- Commas and whitespace are stripped before parsing; the grammar only describes shape, **semantic checks happen after parsing** (field names, types, operators, aggregate rules).
- After `insert Name`: `{` = single row, `[` = bulk.
- In a selection, a name followed by `(` is an aggregate call (`sum avg min max` are reserved, so no ambiguity).
- In an `update` setter, `{` after `:` can only start `{inc: n}`.
- `alter ... add` reuses the `field` rule, so `@primary`/`@unique` parse fine and must be rejected semantically.

## 6. Coding guidelines for agents

- **Language/stack**: C/C++. Avoid heavy dependencies; prefer the standard library. Justify any new dependency against the "small, memory-light" goals.
- **Memory**: avoid unbounded allocations, avoid materialising full result sets when streaming is possible, prefer constant-memory algorithms (as aggregates require).
- **No planner/optimizer**: implement queries as a single pass over rows or direct B-tree lookups. Do not add join algorithms, temp tables or sort-merge machinery.
- **Parser**: hand-written recursive descent, LL(1), no backtracking, no parser generators unless agreed.
- **Atomicity**: any operation that can fail midway (bulk insert, cascade delete, multi-row update, multi-action alter) must leave the file unchanged on error.
- **Unicode**: do not add Unicode case-folding tables; `ilike` is ASCII-only by design.
- **Time**: UTC only, no time-zone database, no sub-second precision.
- **Errors**: use exactly the error codes above, always with `line`/`col` where applicable and a useful message (e.g. failing bulk row index).
- **Determinism**: results without `order` must be in ascending primary-key order.
- **Don't expand scope**: if a feature is listed as out of scope, don't add it "just in case". Raise it instead.

## 7. Testing expectations

- Add tests for every statement type, including each error code from section 4.7.
- Cover edge cases explicitly called out in the spec: null semantics in `where`, empty-set aggregates, `sum` overflow, `inc` on null, duplicate aggregate, `offset` without `limit`, `where: {}`, cascade chains and self-referencing cycles, bulk insert atomicity and `@unique` within a bulk, `alter` all-or-nothing, `now` consistency within one statement, `DateTime` literal validation, `ilike` with non-ASCII characters.
- Parser tests should include comments, optional `;`, commas as whitespace and reserved-word misuse.
- Use the example in spec section 11 (Person/Post) as an end-to-end smoke test.

## 8. Known gaps and ambiguities in the docs

Flag these to the maintainers instead of guessing:

1. **Storage engine specification is missing**: values for max `String` length and max rows per bulk insert are undefined.
2. The `Reading` and `Counter`/`Account` types in spec examples are never defined with `create type`; treat them as illustrative.
3. Spec section 10 uses an alias-like syntax (`posts: Post.author`) although aliases are out of scope. It is a *proposal*; do not implement without approval.
4. `now` is a reserved word, yet appears in `@default(now)` and as a literal; the parser must treat it as a literal/keyword in those positions.
5. The `.tbd` on-disk format, API surface (C API / CLI) and build system are not described in the provided documents. Ask before inventing them. The spec mentions a CLI and schema-based code generators as users of introspection.

## 9. Project metadata

- Authors: group **Terry** (university project)
- Documentation hierarchy: Project documentation → Product documentation → Technical design document
- Example data used across docs: types `Person` (`id`, `name`, `age`) and `Post` (`id`, `title`, `author`, `views`, `created`)
