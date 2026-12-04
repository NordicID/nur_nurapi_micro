# AGENTS.md

NurMicroApi: a C99 API for Nordic ID NUR UHF RFID modules on microcontrollers. No OS, no heap,
no C library needed; the application provides the serial transport and the buffers.
User documentation: https://nordicid.github.io/nur_nurapi_micro/ (source in `docs/`).

## Layout

| Path | Contents |
| --- | --- |
| `source/` | The library: `NurMicroApi.c`, `NurMicroApi.h` (API), `NurProtocol.h` (packets), `NurApiConfig.h` (options) |
| `examples/` | Console samples for Windows and Linux (`common/` has the serial transport) and `mcu_template/` |
| `docs/articles/` | The guide, one Markdown file per chapter (`NN-name.md`) |
| `docs/viewer.html`, `docs/index.html` | Viewer and landing page of the Pages site (`index.html` is a `string.Template`) |
| `scripts/build_docs.py` | Builds the docs into `docs/output/` (not committed); `--check` validates them |
| `scripts/version.sh` | Version checks for releases |
| `tests/` | Unit tests of `build_docs.py` |

## Commands

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release && cmake --build build   # library + samples
python scripts/build_docs.py --check            # doc comments, articles, links, API names
python -m unittest discover -s tests -t .       # docs generator tests
python scripts/build_docs.py                    # docs into docs/output/
bash scripts/version.sh check                   # header and CHANGELOG.md agree (add a tag to check it too)
```

CI (`.github/workflows/ci.yml`) runs all of these, plus a Cortex-M0 build; it runs on pull requests
and is called by `release.yml`. `deploy-pages.yml` publishes the docs after a release.

## Documentation rules

- Every public function (`NURAPICONV NurApi*` in `NurMicroApi.h`) has a `/** ... */` doc comment
  directly above it, under a `// --- Section ---` marker, with an `@param` for each parameter in
  order and an `@return`. Say where the result is found (which `hApi->resp` member) and mark
  volatile settings and irreversible operations. `--check` enforces the comment, the parameters and
  the names, not the rest.
- Structs that functions take or return are documented, members with `/**< ... */`.
- Doc comments name only functions and `NUR_*` identifiers this API has; comments copied from the
  full NurApi often do not, and `--check` fails on them.
- Articles link each other as `NN-name.md#anchor` and write API names in backticks; `--check`
  validates both. A guide heading must not repeat a reference heading (e.g. `` `NurApiPing()` ``).
- Keep the docs accurate to `NurMicroApi.c`: the reference is read by people and AI assistants.

## Pitfalls

- Library changes must keep the samples and the Cortex-M0 build working; CI builds the library and
  the samples with `-Werror`. Comment-only
  header changes must leave the compiled objects byte-identical.
- The API counts timeouts in transport read calls, about 1 ms each; it is not re-entrant (the
  packet parser has one global state).
- The TX buffer is not bounds-checked when commands are built.
- Keep each file's line endings: Windows checkouts with `core.autocrlf` have CRLF in the working
  tree; `.gitattributes` forces LF for `*.sh` and `CHANGELOG.md`, which bash and awk parse.
- Use `NUR_ERROR_*` names, never numeric codes. MSVC is not supported (Windows builds use MinGW-w64).
