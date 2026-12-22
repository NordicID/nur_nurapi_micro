# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added
- USB HID keyboard mode of the Stix and FR1 readers and of NUR3 modules that have it enabled,
  in which the module reads tags by itself and types them to the USB host as key strokes: `NurApiHidGetConfig()`,
  `NurApiHidSetConfig()`, `NurApiHidGetFormat()`, `NurApiHidSetFormat()` and `NurApiHidTest()`,
  the `NUR_HID_*` constants, the sample `10_hid_keyboard` and a guide chapter. Modules and
  firmware without the feature answer `NUR_ERROR_INVALID_COMMAND`.

## [1.0.0] - 2026-12-04

### Added
- Developer documentation on GitHub Pages (https://nordicid.github.io/nur_nurapi_micro/): a guide and an API reference
  generated from the headers, as one Markdown file for people and AI coding assistants, plus
  `llms.txt`. Built by `scripts/build_docs.py` and deployed by the release workflow.
- Doc comments for every public function, the API handle and the protocol structures in the
  headers; CI checks that they stay complete and consistent.

### Fixed
- Header comments that described the full NurApi instead of this API (functions and structures
  it does not have), and `NurApiConfig.h` comments that described some options the wrong way round.
- `NurApiProgramApp()` and `NurApiProgramBootloader()` resent a corrupted packet when they retried
  after an error response.
- `NurApiWriteTag()` sent an invalid command for more than 124 words (122 with `RW_EA2`); it now
  returns `NUR_ERROR_INVALID_PARAMETER`. So does `NurApiPermalock()` when locking with a `range`
  above 124.
- `NurApiGetGen2XConfig()` returned success without a result when the response had an unexpected
  size; it now accepts longer responses and returns `NUR_ERROR_INVALID_PACKET` for shorter ones.
- `NurApiGetRegionInfo()` with the new `NUR_REGIONID_CURRENT` (0xFF, -1) returns the current region
  instead of failing.
- `NUR_REGIONID_LAST` is the number of regions (it was 0xFF), and the 12 missing `NUR_REGIONID_*`
  regions from Morocco to Singapore 2 are defined.
- `NurApiGetErrorMessage()` has a text for `NUR_ERROR_SERVER`.
- Build errors when only `HAVE_NUR_STRNCPY` is undefined, when `IMPLEMENT_CRC16` is undefined
  without defining `CRC16_START`, with `CONFIG_MEMBER_ACCESS` in C++, and when `SET_WORD` is used
  without `CONFIG_MEMBER_ACCESS`.
- The tables of `HAVE_ERROR_MESSAGES` and `HAVE_CRC16_LOOKUP` are constant, so they no longer take RAM.
- Samples `02_inventory`, `04_inventory_read` and `mcu_template` missed tags when the last of
  several antennas found none.

## [0.9.0] - 2026-12-02

Initial versioned release.

[Unreleased]: https://github.com/NordicID/nur_nurapi_micro/compare/v1.0.0...HEAD
[1.0.0]: https://github.com/NordicID/nur_nurapi_micro/releases/tag/v1.0.0
[0.9.0]: https://github.com/NordicID/nur_nurapi_micro/tree/8956a1214764e77da877fcf8e1dbb1adc1ca44fa
