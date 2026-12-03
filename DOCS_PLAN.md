# Plan: Developer documentation and GitHub Pages deployment

Branch: `api-docs`, created from `master` after the `versioning-and-ci` PR is merged. This work depends on its
`scripts/version.sh`, `release.yml` and `examples/`. Make one commit per phase or task group.

## Goal
Publish developer documentation for NurMicroApi on GitHub Pages, built the same way as
[nur-micro-python-lib](https://github.com/NordicID/nur-micro-python-lib) (`scripts/build_docs.py`, `docs/articles/`,
`docs/viewer.html`, `.github/workflows/deploy-pages.yml`):

- `nurmicroapi.api.md`: a single Markdown reference for people and AI coding assistants. It has two parts:
  - the **Guide**, written by hand in `docs/articles/NN-*.md`;
  - the **API Reference**, generated from the headers: functions, the handle, enums, error codes, the parameter and
    response structs, and the configuration macros.
- `llms.txt`: a short manifest that agents can use to find the docs.
- `index.html`: the landing page. `viewer.html`: a Markdown viewer with search and a sidebar.
- A deployment workflow that publishes the docs to `https://nordicid.github.io/nur_nurapi_micro/` for every release, or
  when run by hand.

## Constraints and decisions
- **Generator:** a Python script that uses only the standard library (`scripts/build_docs.py`, Python 3.9+). It parses
  the headers with regular expressions, as the reference repository does. It does not use libclang or Doxygen.
  - Doxygen was rejected because it produces an HTML site, not the single Markdown file that the reference repo and AI
    assistants use. It would also add a tool dependency to CI.
  - The doc comments stay in Doxygen syntax (`/** ... @param ... @return ... */`, `/**< ... */`), so Doxygen can still
    read the headers later.
- **Library code is not changed.** Only comments in `source/*.h` change, and declarations may move between
  sections. The compiled output must stay byte for byte the same. P1.6 checks this by comparing gcc objects locally,
  and with the `arm-none-eabi-size` output from CI.
- **Coverage is required.** In the generator, `--check` fails when:
  - a public function (any `NURAPICONV NurApi*` declaration, with or without `NUR_API`) has no doc comment;
  - a function's `@param` names do not match its parameters;
  - an article links to an article that does not exist.
  - The current state: most of the ~58 public functions in `source/NurMicroApi.h` have no doc comment, so the
    headers are documented first (Phase 1). About 19 of them, for example `NurApiTuneAntenna`, `NurApiEnterBoot`
    and `NurApiProgramApp`, are declared without the (empty) `NUR_API` macro. The parser keys on `NURAPICONV`
    instead.
- **Source of truth:** the version comes from `scripts/version.sh get`, which reads `NUR_MICRO_API_VERSION_*`. It is
  not repeated anywhere else.
- **The articles use code from the samples** where possible, and every API name they mention must exist. In
  `--check`, every backticked `NurApi*`, `NUR_*` or `struct NUR_*` name in the articles must be found in the parsed
  headers, so renamed or removed names are caught.
- **The look matches the Python docs.** `docs/viewer.html` and the `index.html` template are copied from
  nur-micro-python-lib (the same organization and the same Brady design tokens) and only renamed for this project.
- **Generated output is not committed.** `docs/output/` goes in `.gitignore`.
- **Pages setup is done by hand.** The repository admin sets Settings → Pages → Source to "GitHub Actions". Tasks that
  need admin rights or a published release are marked **(manual)**.

### Workflow trigger pitfall (decided)
The reference repository deploys on `release: published`. Here that event would never fire: `release.yml` creates the
release with `GITHUB_TOKEN`, and GitHub does not start new workflow runs from events caused by `GITHUB_TOKEN`.
Instead:
- `deploy-pages.yml` has two triggers, `workflow_call` and `workflow_dispatch`;
- `release.yml` calls it as a final job, `needs: release`, and grants `pages: write` and `id-token: write`;
- the `github-pages` environment's deployment rule must allow tags `v*`. By default it allows only the default
  branch, so a deployment started from a tag would be rejected. This is part of **P6.4 (manual)**.

---

## Phase 0 - Start
- [x] **P0.1** Create the `api-docs` branch from up-to-date `master` and commit this plan file.

## Phase 1 - Document the public API in the headers
Use this doc comment form for every public function, directly above its declaration (no `@fn`, because the
declaration follows):

```c
/** Run one inventory round and store the tags found in the module's tag buffer.
 *
 * Results are in hNurApi->resp->inventory (tags found, tags in memory, rounds, collisions, Q).
 * An empty field returns NUR_ERROR_NO_TAG, which callers normally treat as "no tags", not as
 * a failure. Fetch the tags with NurApiFetchTags() or NurApiFetchTagAt().
 *
 * @param hNurApi Handle with transport and buffers set up.
 * @param params  Q, session and rounds; NULL uses the module setup values.
 * @return NUR_SUCCESS or a NUR_ERROR_* code.
 * @sa NurApiInventoryEx(), NurApiClearTags()
 */
```

The first sentence becomes the summary line in the reference. Say where the result is found (which `hApi->resp.*`
member, or an output parameter), and whether the function is destructive or changes only volatile (RAM) settings.

- [x] **P1.1** Add `// --- Section ---` markers to `source/NurMicroApi.h` that group the functions. The generator
  uses them as reference headings: Handle and transport, Connection and module info, Module setup, Inventory, Tag
  access, Lock, kill and permalock, Events, RF and antenna, GPIO, Gen2X, Diagnostics, Firmware update, Packets,
  Utilities. Move only comments and blank lines; reorder declarations only if a section would otherwise be split.
  (GPIO, Diagnostics and Packets were added for functions the original list missed.)
- [x] **P1.2** Document the connection and module info functions: `NurApiPing`, `NurApiGetVersions`,
  `NurApiGetReaderInfo`, `NurApiGetDeviceCaps`, `NurApiGetFWINFO`, `NurApiGetRegionInfo`, `NurApiSetBaudrate`,
  `NurApiGetBaudrate`, `NurApiSetupPacket`, `NurApiXchPacket`. (Also `NurApiGetMode`, `NurApiGetAntennaMap`,
  `NurApiModuleRestart`, `NurApiGetErrorMessage` and `NurCRC16`.)
- [x] **P1.3** Document the module setup and inventory functions: `NurApiGetModuleSetup`, `NurApiSetModuleSetup`,
  `NurApiStoreCurrentSetup`, `NurApiInventory`, `NurApiInventoryEx`, `NurApiGet/SetInventoryReadConfig`,
  `NurApiFetchTags`, `NurApiFetchTagAt`, `NurApiParseTagXPC`, `NurApiClearTags`, `NurApiStopContinuous`,
  `NurApiGetCustomHoptableEx`. (Also `NurApiScanSingle` and `NurApiTraceTag`.)
- [x] **P1.4** Document the tag access functions: `NurApiReadTag`, `NurApiWriteEPC`, `NurApiWriteEPCByEPC`,
  `NurApiWriteTagByEPC`, `NurApiWriteSingulatedTag32`, `NurApiWriteTag`, `NurApiSetLockRaw`, `NurApiKillTag`,
  `NurApiPermalock`. Mark the irreversible operations, and `NurApiWaitEvent`. (Also the RF and antenna, GPIO,
  Gen2X, diagnostics and firmware update functions, and the existing `@fn` comments rewritten to the same form.)
- [x] **P1.5** Document `struct NUR_API_HANDLE` member by member with `/**< */`: what the application must set,
  which members the API owns, and the transport callback contract (based on `examples/common/transport.h`). Also
  document the members of the parameter and response structs in `source/NurProtocol.h` that public functions use
  (`NUR_CMD_*_PARAMS`, `NUR_IDBUFFER_ENTRY`, `NUR_CUSTOMHOP_PARAMS_EX` and the `resp` union types).
- [x] **P1.6** Check that only comments changed: CI is green, and the Cortex-M0 `arm-none-eabi-size` output is the
  same as on `master`.
  Verified locally after every Phase 1 commit: gcc objects of `NurMicroApi.c` are byte-identical to `master` in the
  default, sample (`nur_sample_config.h`) and MCU (`nur_mcu_config.h`, `-Os`) configurations, and the CMake build of
  the samples (`-Werror`) passes. The CI run, including `arm-none-eabi-size`, happens on the PR.

**Done when:** every `NUR_API` declaration has a doc comment whose `@param` names match its parameters. Phase 2's
`--check` enforces this.

## Phase 2 - Header parser and `--check`
- [x] **P2.1** Add `scripts/build_docs.py` with a header model. The parser reads:
  - **functions:** `NUR_API <ret> NURAPICONV Name(...)`, including multi-line parameter lists, with the doc comment
    directly above and the nearest `// ---` section;
  - **enums:** name, doc comment, and each member's value and `/**<` comment;
  - **structs:** members with their types, array sizes and `/**<` comments, from `NurMicroApi.h` and `NurProtocol.h`;
  - **`#define` constants:** value and comment, including the configuration options in `NurApiConfig.h`, active or
    commented out.

  Strip the copyright block. Turn Doxygen tags into Markdown: `@param` into a table, `@return` and `@sa` into links
  to reference anchors.
- [x] **P2.2** Add the `--check` mode: missing doc comments, `@param` mismatches and article checks. It exits with a
  non-zero status and lists every problem, not only the first one.
- [x] **P2.3** Have `--check` read the version through the same parser that `scripts/version.sh` uses. It fails if the
  header has no version macros.
  (Done with the same regular expression as `version.sh`, so it also runs on Windows without bash; the tests in P5
  compare the two where bash is available. `--check` also fails when a doc comment names a function or `NUR_*`
  identifier the headers do not define. That caught 54 references copied from the full NurApi, for example
  `NurApiSetLock()` and `struct NUR_MODULESETUP`, which were fixed in the headers.)

**Done when:** `python scripts/build_docs.py --check` prints `OK` on the Phase 1 headers, and fails as expected when a
doc comment is temporarily removed.

## Phase 3 - Guide articles (`docs/articles/`)
Each article starts with `# Title`. It links to other articles as `NN-name.md` (the generator rewrites these links to
anchors) and to samples with repository links. Code blocks are C and come from, or match, `examples/`.

- [x] **P3.1** `01-overview.md`: what the API is and is not (plain C99, no OS, no heap, optional libc); its features
  and what is out of scope; the architecture (transport → protocol packets → `NurApi*` → `hApi->resp`); a file map of
  `source/`; the conventions (return codes, results in `resp`, `NUR_ERROR_*` names).
- [x] **P3.2** `02-porting.md`: what to implement. This covers `TransportReadDataFunction` (which also acts as the clock:
  about 1 ms of waiting when no data arrives, then `NUR_ERROR_TR_TIMEOUT`), `TransportWriteDataFunction`, `UserData`,
  and the TX and RX buffers. Base it on `transport.h`, `transport_posix.c`, `transport_win32.c` and
  `mcu_template/nur_port.c`.
- [x] **P3.3** `03-configuration.md`: `NurApiConfig.h` options, `NUR_INCLUDE_CONFIG`, and the rule that the library and
  the application must be compiled with the same definition. Include a table of each option's effect on code size, with
  numbers from the CI `arm-none-eabi-size` step.
  (The article gives the CI-measured Cortex-M0 totals already in README.md, about 10 KB with all features and about
  8 KB without the generic read and write functions, and points to the CI job for exact sizes. There is no local
  arm toolchain for a per-option table. The `NurApiConfig.h` comments were rewritten: several described the
  opposite of the default, e.g. "Comment out to leave out error messages" on a commented-out option.)
- [x] **P3.4** `04-memory.md`: sizing the RX and TX buffers, `NurApiFetchTagAt` compared with `NurApiFetchTags`, the
  effect of Q and session on the tag count, packed structs and compilers (GCC, Clang, Arm Compiler 6, IAR), and
  `CONFIG_MEMBER_ACCESS`.
- [x] **P3.5** `05-connecting.md`: connecting, ping, application or bootloader mode, versions, reader info, device caps
  (sample 01).
- [x] **P3.6** `06-module-setup.md`: get and set module setup, setup flags, the difference between volatile settings
  and `NurApiStoreCurrentSetup`, TX level, antennas and AutoTune (sample 08).
- [x] **P3.7** `07-inventory.md`: clearing, running an inventory and fetching tags, the `NUR_IDBUFFER_ENTRY` layout, XPC
  parsing, and "no tags" not being an error (sample 02).
- [x] **P3.8** `08-select-filters.md`: `NurApiInventoryEx` with Gen2 Select (sample 03), and inventory with a read
  (sample 04).
- [x] **P3.9** `09-tag-access.md`: read, write, write EPC, and singulation by EPC or by mask (sample 05).
- [x] **P3.10** `10-lock-kill-permalock.md`: the irreversible operations, with warnings (sample 06).
- [x] **P3.11** `11-events.md`: `UnsolEventHandler`, `NurApiWaitEvent`, notifications that arrive during a command,
  and why streaming is not recommended (sample 07).
- [x] **P3.12** `12-firmware-update.md`: bootloader mode, `NurApiProgramApp` and its progress callback (sample 09).
- [x] **P3.13** `13-errors.md`: return codes, the transport errors, and `HAVE_ERROR_MESSAGES` with
  `NurApiGetErrorMessage`.
- [x] **P3.14** `14-protocol.md`: the packet format and CRC-16, with a link to
  [nur_sdk Embedded MCU](https://github.com/NordicID/nur_sdk/tree/master/embedded), and when to use `NurApiXchPacket`.

**Done when:** `--check` passes, including the checks on article links and API names.

After the simplify pass, the errors article moved up to `06-errors.md`, because it is needed during bring-up; articles
06-12 above are now 07-13. `02-porting.md` gained a "Threading, timing and recovery" section and took over
"Debugging the link" from the protocol article. `--check` also verifies `#anchor` targets of links between articles.

## Phase 4 - Build the outputs
- [x] **P4.1** API Reference rendering, in this order:
  - **API summary table:** function and first sentence, grouped by section.
  - **One heading per function:** `` #### `NurApiInventory(hApi, params)` ``, a C signature block, the description,
    a parameter table, and what the function returns and where the result is found.
  - **`struct NUR_API_HANDLE`.**
  - **Enums:** a table per enum.
  - **Error codes:** a table of value, name and description.
  - **Structs:** a member table for each parameter and response struct.
  - **Configuration macros.**

  Keep the headings easy to search, as in the reference: ``Function `X` ``, ``Struct `X` ``, ``Enum `X` ``.
- [x] **P4.2** Assemble `nurmicroapi.api.md` with a header (generation time, version, source URL), then the Guide
  (headings moved down two levels), then the API Reference.
- [x] **P4.3** Generate `llms.txt`:
  - a one-line description, the version, and a link to the full reference;
  - a build and integration snippet;
  - a minimal porting and inventory example in C;
  - key rules: return codes, results in `hApi->resp`, buffer sizing, the shared `NUR_INCLUDE_CONFIG`, and which
    operations are irreversible;
  - a list of functions with their summaries.
- [x] **P4.4** Copy `docs/viewer.html` from nur-micro-python-lib. Change the title and product name, and make sure
  highlight.js highlights `c`, `cmake` and `sh` code blocks.
- [x] **P4.5** Generate `index.html` from the reference template. Replace the "Install" panel with an "Integrate"
  panel (add the sources, or `add_subdirectory`, and link `nurmicroapi`), and keep the "Using these docs with AI
  assistants" panel. Add links to the release downloads and the examples. Also write `.nojekyll`.
- [x] **P4.6** Add `docs/output/` to `.gitignore`.

**Done when:** `python scripts/build_docs.py` writes these four files to `docs/output/`, and the viewer shows the
generated reference correctly when opened locally through `python -m http.server`.

Notes from the implementation:
- Function headings are ``#### `NurApiInventory()` `` (the prototype follows in a code block), so anchors stay
  stable when parameters change.
- The build fails if any in-page link in the generated file has no matching heading. A render check with the
  viewer's `marked` 15.0.12 found 2 groups, 35 pages, all 183 tables, and every one of the 504 in-page links
  resolving. The output was also served with `python -m http.server`. A visual check in a browser is left to a
  person.
- `nurmicroapi.api.md` is about 190 KB (about 48k tokens). Structures and enums are about 55 KB of that. Enums
  marked "Not used by NurMicroApi" are left out. `llms.txt` (13 KB) is the short entry point for agents.
- `--check` also requires a doc comment on every struct reachable from a public function's parameters, a
  callback typedef or the response union, which found the undocumented `NUR_PRGPROGRESS_DATA`.

## Phase 5 - Tests and CI
- [x] **P5.1** Add `tests/test_docs.py` (unittest, as in the reference). It checks that:
  - every output file is written and is not empty;
  - every `NUR_API` function has its own heading;
  - every article title appears in the output;
  - no `NN-*.md` link is left unrewritten;
  - key names (`NUR_ERROR_TR_TIMEOUT`, `NUR_API_HANDLE`, `NurApiInventoryEx`, `HAVE_ERROR_MESSAGES`) appear in the
    reference;
  - the parser handles a small fixture header with multi-line parameters, `/**<` comments and a missing doc comment.
- [x] **P5.2** Add a `docs` job to `ci.yml`. It sets up Python, then runs `build_docs.py --check`, the unit tests and
  the build, and uploads `docs/output` as an artifact so reviewers can look at the docs on a PR. Pages deployment
  is not part of this job.

**Done when:** the CI `docs` job is green on the PR, and fails when a doc comment is removed.

Locally: 23 tests pass, including the comparison with `scripts/version.sh get` (it is skipped when bash is not
available). The fixture tests cover the failure cases: a missing doc comment, wrong `@param` names, unknown names,
and broken article links and anchors. The CI run itself happens on the PR.

## Phase 6 - Deploy to GitHub Pages
- [x] **P6.1** Add `.github/workflows/deploy-pages.yml` with:
  - triggers: `workflow_call` and `workflow_dispatch`;
  - `concurrency: pages` with `cancel-in-progress: false`;
  - a `build` job: checkout, set up Python, `--check`, tests, build, then
    `actions/upload-pages-artifact` with `path: docs/output`;
  - a `deploy` job with `environment: github-pages` and `actions/deploy-pages`;
  - `pages: write` and `id-token: write` granted only to the deploy job.
- [x] **P6.2** In `release.yml`, add a `pages` job (`needs: release`, `uses: ./.github/workflows/deploy-pages.yml`)
  that passes `pages: write`, `id-token: write` and `contents: read` through. A failed docs deployment must not undo
  the release: it runs after the release and can be run again by hand with `workflow_dispatch`.
- [x] **P6.3** Use the same major action versions as the existing workflows: `checkout@v4`, and the current majors of
  `setup-python`, `upload-pages-artifact` and `deploy-pages`.
- [ ] **P6.4 (manual)** In the repository settings, set Pages → Source to "GitHub Actions". Then, under Environments →
  `github-pages`, add a deployment tag rule for `v*`. Keep the default-branch rule, so `workflow_dispatch` works from
  `master`.
  Status 2026-12-03: Pages is enabled with source "GitHub Actions". The `github-pages` environment allows only the
  `master` branch, so the `v*` tag rule is still to be added.

**Done when:** a manual `workflow_dispatch` run from the branch, or from `master` after the merge, deploys the docs,
and the landing page, viewer, `nurmicroapi.api.md` and `llms.txt` load from `nordicid.github.io/nur_nurapi_micro/`.

## Phase 7 - Link everything and verify
- [x] **P7.1** `README.md`: add a "Documentation" section near the top that links to the Pages site and `llms.txt`.
  In the "Releasing" steps, say that the docs are deployed by the release workflow, and that the deploy can be run
  again with Actions → Deploy docs → Run workflow.
- [x] **P7.2** Add a "Documentation" note to `examples/README.md` and `mcu_template` that links to the matching
  articles.
- [x] **P7.3** Add a `CHANGELOG.md` `[Unreleased]` entry: "Added: developer documentation site (GitHub Pages),
  generated API reference and `llms.txt`; doc comments for every public function."
- [x] **P7.4** Add a short "Documentation" section to `AGENTS.md` (or create the file if it is still missing). It should
  say that new or changed `NUR_API` functions need a doc comment, and that `build_docs.py --check` must pass.
- [ ] **P7.5 (manual)** After the next release tag: confirm that `release.yml` → `pages` deploys, and that the
  version on the site matches the tag.
- [ ] **P7.6 (manual)** Give `nurmicroapi.api.md` to an AI assistant and ask it to write a minimal inventory program
  for a new MCU. Fix any gaps in the docs that this shows.

## Phase 8 - Before merge
- [ ] **P8.1** Run the simplify and review pass on the whole branch.
- [ ] **P8.2** Remove this plan file in its own commit.
