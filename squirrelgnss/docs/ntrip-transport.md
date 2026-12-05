# NTRIP live transport (SquirrelGNSS)

Lane `-2eaf`. Builds on the buffer-fed `sqntrip` skeleton (#147).

## What this adds

- **`SqntIo`**: injectable read/write/close so unit tests and hosts share one
  client path.
- **`SqntMemIo`**: in-memory caster for offline tests (synthetic reply bytes).
- **`SqntClient`**: builds a GET via `sqnt_build_request`, writes it, pumps
  bytes into `SqntParser`.
- **`SqntTcp`**: portable TCP connect (POSIX sockets / Winsock), plus
  `listen_loopback` / `accept` for local synthetic casters on `127.0.0.1`.
  POSIX writes use `MSG_NOSIGNAL` / `SO_NOSIGPIPE` so a dropped caster cannot
  SIGPIPE-kill the process.
- **TLS**: `use_tls` is accepted and fails cleanly today
  (`sqnt_tls_supported() == 0`). CONTINUANCE asks not to bolt on a third-party
  TLS stack; unauthenticated NTRIP over TCP remains the supported live path.

## Desktop credential input

The CLI reads credentials only from redirected standard input with
`--credentials-stdin`. Supply a username on the first line and the password
on the second. Use a private file or a secret manager that emits the two
lines. The previous `--user` and `--pass` arguments are rejected.

Authenticated connections require verified TLS. Until that transport is
available, the CLI rejects authenticated requests before reading credentials
or connecting. For a build with verified TLS, the invocation is:

```sh
./build/squirrelgnss ntrip caster.example:2101 NEAR --tls --credentials-stdin < "$HOME/.ntrip-credentials"
```

## Spec notes

An outgoing TCP connection has 10 seconds from the first response read to
collect headers and body data. Partial progress does not extend that window.
This bound applies to response reads after connecting and sending the request.

Public NTRIP 1.0 (RTCM Paper 200-2004/SC104-STD) and NTRIP 2.0 HTTP headers.
Correction bodies are framed by `sqrtcm` (see `docs/rtcm-decode.md`).

## Android

The same `SqntIo` / `SqntClient` / `SqntTcp` path is linked into
`libsqgnss_jni.so` for the SquirrelGNSS app. Memio synth and `127.0.0.1`
loopback cover CI; live dial is an operator UI action. See
`docs/android-ntrip.md`.

## CI / safety

- `tests/test_ntrip.c` uses memory I/O and `127.0.0.1` loopback only.
- No remote caster, no credentials in the tree.
- CLI: `ntrip-synth` is CI-safe; `ntrip HOST:PORT …` is for operators and is
  not invoked from `cli_smoke.sh` against a real host.
- Android host smoke (`make test-jni`) and instrumented tests follow the same
  rule.
