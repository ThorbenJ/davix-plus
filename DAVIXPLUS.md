# davix+

davix+ is a long-lived fork of [CERN Davix](https://github.com/cern-fts/davix) 0.9.0
(`R_0_9_0`). C++ symbols stay in the `Davix` namespace. The installed artefact
is `libdavix+` so a stock Davix and davix+ can sit on the same prefix.

License: LGPL-2.1-or-later. Existing files keep CERN copyright. New files are
the same license, copyright Thorben Jändling, derived from CERN Davix.

## Why this fork

CERN Davix stages POSIX writes in a temp file and commits them as one HTTP PUT.
That PUT does not survive Nextcloud PHP upload limits on large SMB saves.

davix+ adds:

1. Nextcloud WebDAV **chunked upload v2** on write-close (`NextcloudIO` on the
   existing I/O chain, same hook as S3/Azure multipart).
2. A **C ABI** (`davix.h`) around Context / RequestParams / DavPosix for a later
   C Samba VFS (`vfs_ceph` pattern). The VFS must have no Nextcloud knowledge.
3. Samba-facing POSIX fixes: open-for-update GET into staging, real `pwrite`,
   staging directory on RequestParams, staging `fileno`.

Grid, S3, Azure, Swift, and TPC stay in the tree.

## Install collision with stock Davix

A non-dev prefix install does not overwrite CERN Davix files:

| Kind | stock davix | davix+ |
|------|-------------|--------|
| shared library | `libdavix.so` | `libdavix+.so` |
| headers | `include/davix/` | `include/davix+/` |
| pkg-config | `davix.pc` (`-I${includedir}/davix`) | `davix+.pc` (`-I${includedir}/davix+`) |
| tools | `davix-get`, `davix-put`, … | `davix+-get`, `davix+-put`, … |
| man | `davix-get.1`, `libdavix.3` | `davix+-get.1`, `libdavix+.3` |
| docs | `share/doc/davix/` | `share/doc/davix+/` |

Test binaries (`davix-unit-tests`, `davix-tester`) stay in the build tree and
are not installed.

Internal source still lives under `include/davix/`. `#include <davix.hpp>` and
`#include <davix.h>` work with `pkg-config --cflags davix+`.

## Nextcloud

- Explicit: `RequestProtocol::Nextcloud` plus files root, uploads root, and
  userid on `RequestParams`. Samba always uses this path. Roots are **not**
  parsed from the open URL (operators may rewrite `/remote.php/dav/`).
- Auto: when protocol is `Auto`, detect from PROPFIND XML namespaces
  `{http://owncloud.org/ns}` / `{http://nextcloud.org/ns}` or from
  `X-OC-Mtime: accepted`. Never from the URL path. Cache by host on `Context`.
- POSIX stat: protocol Nextcloud (or Auto after that Context cache) uses
  Depth-0 PROPFIND like WebDAV, so collections are `S_ISDIR`. Protocol
  Http stays HEAD (always `S_IFREG`). `davix_posix_stat` always emits
  `st_nlink >= 1` (2 for directories, 1 for files when the server omits
  nlink), a stable non-zero `st_ino` (64-bit FNV-1a of the canonical URL;
  trailing slash stripped; birthday ~2^32 URLs), and a per-Context
  non-zero `st_dev`. Samba `VALID_STAT` is `st_ex_nlink != 0`.
- POSIX 404 is final: AutoRetry does not retry `FileNotFound` (or other
  definitive statuses: exist/directory/handle/auth). Neon already maps HTTP
  404 once; the previous three attempts were AutoRetry on `statInfo`, which
  also taxes `open(O_CREAT)` and POSIX unlink. Metalink replica failover on
  a 404 of the primary is unchanged. Default operation retry stays 3 for
  transient failures. There is no C ABI retry knob.
- Local staging errno is POSIX: mkstemp / lseek / pwrite failures use
  `errno_to_davix_exception`, so `EACCES` is `PermissionRefused` and
  `davix_error_to_errno` returns `EACCES` (not `EIO` via `SystemError`).
  `ENOSPC` maps to `InsufficientStorage`. Logic errors without an errno
  stay `SystemError`.
- Chunk v2 (NC 35/36): MKCOL `{uploads}/{id}/`, PUT `00001`…N, MOVE `{id}/.file`
  with `Destination`, `OC-Total-Length`, `X-OC-Mtime`. Abort is DELETE of the
  upload folder. Default threshold 100 MiB, chunk size 10 MiB (min 5 MiB except
  last). Below threshold: one PUT plus `X-OC-Mtime`.
- HTTP basic (Nextcloud app / device token): use the **neon** backend. The curl
  backend still lacks basic auth (upstream issue #81). Default backend is neon.

## Fork / smbd

Create `Davix::Context` in the smbd **child** after prefork. Session pools are
per-Context. Do not share a parent Context across `fork()`.

## HTTP basic

Prefer neon (`DAVIX_USE_LIBCURL` unset, `LIBCURL_BACKEND_BY_DEFAULT=OFF`).
This fork does not implement curl basic auth.

Davix drives neon with `ne_begin_request` and treats a first-request 401 as
fatal, so challenge-response never runs. When `setClientLoginPassword` is set
(or `--userlogin`/`--userpass` on the tools), the neon backend sends
preemptive `Authorization: Basic`. Nextcloud 35 testdev required that for PUT
and PROPFIND.

## Versioning

Library version follows CERN Davix (`0.9.0` at the fork point). GitHub Actions
build `libdavix+.so` for linux amd64 and arm64 on tags matching `v*.*.*`.
