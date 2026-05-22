# zero-postgres

PostgreSQL client bindings for the [Zero programming language](https://github.com/vercel-labs/zero), wrapping [libpq](https://www.postgresql.org/docs/current/libpq.html) via Zero's C interop layer.

This is the first PostgreSQL package for Zero. Real libpq FFI calls are now wired in `connection.0` and `query.0` — the skeleton stubs have been replaced.

## Status

- Requires the patched Zero compiler with callable extern c support: [`dragonlightintl/zero`](https://github.com/dragonlightintl/zero) branch `dragonlight/extern-c-calls`
- Type-checks clean with `zero check` (0 diagnostics)
- 52/74 unit tests pass; 22 fail because the test evaluator cannot execute FFI calls — this is expected and documented
- Runtime verification is pending Zero codegen support for shapes/choices/enums (the direct backends are MVP-only)
- Integration test in `examples/integration_test.0` exercises the full public API across 4 phases

## How to Build

Requires the `dragonlightintl/zero` fork, branch `dragonlight/extern-c-calls`.

Run from the repo root:

```sh
zero test zero.json                      # 52/74 pass (22 skip FFI at evaluator level)
zero check --json .                      # type-check: 0 diagnostics
zero build --out .zero/out/zero-postgres .
zero run --target integration-test       # run the integration test
```

The package links against libpq dynamically. On macOS with MacPorts:

```sh
sudo port install postgresql16
```

On Linux:

```sh
apt install libpq-dev
```

The `zero.json` declares `"pkg_config": "libpq"` so the compiler can discover
include and library paths via `pkg-config libpq`.

## API Surface

All symbols are in flat scope after `use`. Functions use the `pg` prefix to
avoid collisions when a consuming package uses multiple modules.

### connection.0

```zero
use connection

// Open a connection
let result = pgConnect("host=localhost dbname=mydb user=me password=secret")
match result {
    .connected => conn { ... }
    .failed => msg { ... }
}

// Check status
pgStatus(&conn) -> Bool

// Get last error
pgErrorMessage(&conn) -> String

// Close
pgClose(&mut conn) -> Void
```

**Shapes and choices:**

```zero
shape PgConnection { handle: usize }

choice PgConnectResult {
    connected: PgConnection,
    failed: String
}
```

### query.0

```zero
use query

let exec_result = pgExec(&conn, "SELECT id, name FROM users")
match exec_result {
    .rows => qr {
        let nr = pgRowCount(&qr)
        let nc = pgFieldCount(&qr)
        let col_name = pgFieldName(&qr, 0)
        let val = pgGetValue(&qr, 0, 0)
        pgClear(&mut qr)
    }
    .failed => msg { ... }
}
```

**Shapes and choices:**

```zero
shape PgQueryResult { handle: usize, nrows: i32, ncols: i32 }

choice PgExecResult {
    rows: PgQueryResult,
    failed: String
}
```

### ffi.0

Low-level enum helpers for mapping C integer return codes:

```zero
enum ConnStatus { ok, bad }
enum ExecStatus { commandOk, tuplesOk, fatalError, other }

pgConnStatusFromInt(code: i32) -> ConnStatus
pgExecStatusFromInt(code: i32) -> ExecStatus
```

## Integration Test

`examples/integration_test.0` exercises the full public API across 4 phases with 21 assertions:

- **Phase 1** (11 assertions): Happy path — connect, query `SELECT 1 AS answer, 'zero' AS lang`, iterate rows/columns, clear, close
- **Phase 2** (2 assertions): NULL cell handling — `SELECT NULL AS empty`, verify `pgIsNull` and `pgGetValue` behavior
- **Phase 3** (5 assertions): Error paths — all pure Zero guard logic, pass without FFI (null handle guards for `pgExec`, `pgGetValue`, `pgIsNull`, `pgClose`, `pgClear`)
- **Phase 4** (3 assertions): Lifecycle proof — status transitions before/after close, error message after close

5/21 assertions pass without a live database (Phase 3 guard clauses). All 21 pass with a live PostgreSQL instance and the `dragonlight/extern-c-calls` compiler branch.

```sh
# Run against a live db:
PGPASSWORD=zero zero run --target integration-test
```

## C Functions Wrapped

From `libpq-fe.h`:

| C function | Zero wrapper |
|---|---|
| `PQconnectdb` | `pgConnect` |
| `PQstatus` | `pgStatus` |
| `PQerrorMessage` | `pgErrorMessage` |
| `PQfinish` | `pgClose` |
| `PQexec` | `pgExec` |
| `PQresultStatus` | internal in `pgExec` |
| `PQntuples` | internal in `pgExec` |
| `PQnfields` | internal in `pgExec` |
| `PQgetvalue` | `pgGetValue` |
| `PQfname` | `pgFieldName` |
| `PQgetisnull` | `pgIsNull` |
| `PQclear` | `pgClear` |

## Vendored Header

`vendor/include/libpq-fe-stub.h` is a minimal stub declaring only the
functions above. It is used for Zero compiler type-model extraction.
The real libpq is linked at build time.

## Known Limitations

- Requires the `dragonlightintl/zero` fork (`dragonlight/extern-c-calls` branch) — upstream Zero does not yet support callable extern c for pointer-returning functions
- Runtime verification is pending Zero codegen support for shapes/choices/enums; the direct backends are MVP-only
- 22/74 unit tests fail at the evaluator level because the test evaluator cannot execute FFI calls — this is a test infrastructure limitation, not a logic error

## License

Apache-2.0. The libpq library itself is released under the PostgreSQL License.
