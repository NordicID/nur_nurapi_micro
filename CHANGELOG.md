# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- Developer documentation on GitHub Pages (https://nordicid.github.io/nur_nurapi_micro/): a guide and an API reference
  generated from the headers, as one Markdown file for people and AI coding assistants, plus
  `llms.txt`. Built by `scripts/build_docs.py` and deployed by the release workflow.
- Doc comments for every public function, the API handle and the protocol structures in the
  headers; CI checks that they stay complete and consistent.

### Fixed
- Header comments that described the full NurApi instead of this API (functions and structures
  it does not have), and `NurApiConfig.h` comments that described some options the wrong way round.

## [0.9.0] - 2026-12-02

Initial versioned release.

[Unreleased]: https://github.com/NordicID/nur_nurapi_micro/compare/v0.9.0...HEAD
[0.9.0]: https://github.com/NordicID/nur_nurapi_micro/releases/tag/v0.9.0
