---
status: active
---

# Adopt-Bericht — web-gallery_desktop-gallery

Angewendet am 2026-12-08 auf Branch `sdd/adopt` (ausgehend von `main`), Profil `standard`.

## Reifegrad: L1

| Stufe | Kriterium | Erfüllt | Befund |
|---|---|---|---|
| L1 | Verfassung vorhanden | ja | desktop-gallery.sdd |
| L1 | Verfassung ohne Befunde (SDD-001, SDD-002a) | ja | 0 Befunde |
| L2 | PRD und Tech Spec getrennt vorhanden | nein | 0 PRD, 0 Tech Spec |
| L2 | Akzeptanzkriterien mit Kennung | nein | 0 AC-Kennungen, 0 Befunde SDD-021 |
| L3 | CI ruft sdd gate auf | nein | 2 Workflow-Datei(en) |
| L3 | Baseline vorhanden | nein | .sdd/baseline.json |
| L4 | Feature-Artefakte tragen feature: und status | ja | 0 von 0 ohne beide Felder |
| L4 | Archiv konfiguriert | ja | docs/archive |
| L4 | Archivierung aktuell (SDD-050) | ja | 0 Befunde |

**Nächster Schritt (L2):** für das nächste Feature `sdd new --feature <slug>` verwenden.

Der Reifegrad beschreibt den Stand vor der Übernahme.

## Inventar

- Artefaktpfade: Standardpfade von sdd init
- Verfassung: 0
- ADR: 0
- PRD: 0
- Tech Spec: 0
- Plan: 0
- Doku/Exploration: 315
- CI-Workflows: 2 (ruft `sdd gate` auf: nein)

| Datei | Typ | Grund |
|---|---|---|
| `.github/ISSUE_TEMPLATE/feature_spec.md` | Doku/Exploration | kein Muster |
| `.github/actions/doctoc/README.md` | Doku/Exploration | kein Muster |
| `.github/spec-kit/CONSTITUTION.md` | Doku/Exploration | kein Muster |
| `.github/spec-kit/feature_template.md` | Doku/Exploration | kein Muster |
| `.specdd/bootstrap.md` | Doku/Exploration | kein Muster |
| `.specdd/bootstrap.project.md` | Doku/Exploration | kein Muster |
| `AGENTS.md` | Doku/Exploration | kein Muster |
| `CHANGELOG.md` | Doku/Exploration | kein Muster |
| `CLAUDE.md` | Doku/Exploration | kein Muster |
| `GEMINI.md` | Doku/Exploration | kein Muster |
| `README.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/README.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/.github/ISSUE_TEMPLATE/bug_report.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/.github/ISSUE_TEMPLATE/feature_request.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/.github/pull_request_template.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/CODE_OF_CONDUCT.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/README.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/Readme.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/assertions.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/benchmarks.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/ci-and-misc.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/cmake-integration.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/command-line.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/commercial-users.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/configuration.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/contributing.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/deprecations.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/event-listeners.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/generators.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/limitations.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/list-of-examples.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/logging.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/matchers.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/opensource-users.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/other-macros.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/own-main.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/release-notes.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/release-process.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/reporters.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/slow-compiles.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/test-cases-and-sections.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/test-fixtures.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/tostring.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/tutorial.md` | Doku/Exploration | kein Muster |
| `build/_deps/inifile-cpp-src/dep/Catch2/docs/why-catch.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/.github/CODE_OF_CONDUCT.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/.github/CONTRIBUTING.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/.github/PULL_REQUEST_TEMPLATE.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/.github/SECURITY.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/.reuse/README.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/ChangeLog.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/README.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/README.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/docset/README.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/adl_serializer/from_json.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/adl_serializer/index.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/adl_serializer/to_json.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/accept.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/array.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/array_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/at.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/back.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/basic_json.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/begin.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/binary.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/binary_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/boolean_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/cbegin.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/cbor_tag_handler_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/cend.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/clear.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/contains.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/count.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/crbegin.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/crend.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/default_object_comparator_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/diff.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/dump.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/emplace.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/emplace_back.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/empty.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/end.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/erase.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/error_handler_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/exception.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/find.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/flatten.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/from_bjdata.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/from_bson.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/from_cbor.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/from_msgpack.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/from_ubjson.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/front.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/get.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/get_allocator.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/get_binary.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/get_ptr.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/get_ref.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/get_to.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/index.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/input_format_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/insert.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/invalid_iterator.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_array.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_binary.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_boolean.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_discarded.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_null.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_number.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_number_float.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_number_integer.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_number_unsigned.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_object.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_primitive.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_string.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/is_structured.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/items.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/json_base_class_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/json_serializer.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/max_size.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/merge_patch.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/meta.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/number_float_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/number_integer_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/number_unsigned_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/object.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/object_comparator_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/object_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/operator+=.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/operator=.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/operator[].md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/operator_ValueType.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/operator_eq.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/operator_ge.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/operator_gt.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/operator_le.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/operator_lt.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/operator_ne.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/operator_spaceship.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/operator_value_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/other_error.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/out_of_range.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/parse.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/parse_error.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/parse_event_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/parser_callback_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/patch.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/patch_inplace.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/push_back.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/rbegin.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/rend.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/sax_parse.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/size.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/std_hash.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/std_swap.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/string_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/swap.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/to_bjdata.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/to_bson.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/to_cbor.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/to_msgpack.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/to_string.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/to_ubjson.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/type.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/type_error.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/type_name.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/unflatten.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/update.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/value.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/value_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/basic_json/~basic_json.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/byte_container_with_subtype/byte_container_with_subtype.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/byte_container_with_subtype/clear_subtype.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/byte_container_with_subtype/has_subtype.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/byte_container_with_subtype/index.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/byte_container_with_subtype/set_subtype.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/byte_container_with_subtype/subtype.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/back.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/empty.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/index.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/json_pointer.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/operator_eq.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/operator_ne.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/operator_slash.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/operator_slasheq.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/operator_string_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/parent_pointer.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/pop_back.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/push_back.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/string_t.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_pointer/to_string.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/binary.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/boolean.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/end_array.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/end_object.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/index.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/key.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/null.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/number_float.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/number_integer.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/number_unsigned.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/parse_error.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/start_array.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/start_object.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/json_sax/string.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/index.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_assert.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_diagnostics.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_disable_enum_serialization.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_has_cpp_11.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_has_filesystem.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_has_ranges.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_has_static_rtti.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_has_three_way_comparison.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_no_io.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_noexception.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_skip_library_version_check.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_skip_unsupported_compiler_check.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_throw_user.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_use_global_udls.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_use_implicit_conversions.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/json_use_legacy_discarded_value_comparison.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/nlohmann_define_type_intrusive.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/nlohmann_define_type_non_intrusive.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/nlohmann_json_namespace.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/nlohmann_json_namespace_begin.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/nlohmann_json_namespace_no_version.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/nlohmann_json_serialize_enum.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/macros/nlohmann_json_version_major.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/operator_gtgt.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/operator_literal_json.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/operator_literal_json_pointer.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/operator_ltlt.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/ordered_json.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/api/ordered_map.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/arbitrary_types.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/assertions.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/binary_formats/bjdata.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/binary_formats/bson.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/binary_formats/cbor.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/binary_formats/index.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/binary_formats/messagepack.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/binary_formats/ubjson.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/binary_values.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/comments.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/element_access/checked_access.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/element_access/default_value.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/element_access/index.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/element_access/unchecked_access.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/enum_conversion.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/iterators.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/json_patch.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/json_pointer.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/macros.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/merge_patch.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/namespace.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/object_order.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/parsing/index.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/parsing/json_lines.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/parsing/parse_exceptions.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/parsing/parser_callbacks.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/parsing/sax_interface.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/types/index.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/features/types/number_handling.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/home/code_of_conduct.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/home/design_goals.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/home/exceptions.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/home/faq.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/home/license.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/home/releases.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/home/sponsors.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/index.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/integration/cmake.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/integration/index.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/integration/migration_guide.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/integration/package_managers.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/docs/mkdocs/docs/integration/pkg-config.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/tests/fuzzing.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/tests/reports/2016-09-09-nativejson_benchmark/README.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/tests/reports/2016-09-09-nativejson_benchmark/conformance_Nlohmann (C++11).md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/tools/amalgamate/CHANGES.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/tools/amalgamate/README.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/tools/gdb_pretty_printer/README.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/tools/generate_natvis/README.md` | Doku/Exploration | kein Muster |
| `build/_deps/json-src/tools/serve_header/README.md` | Doku/Exploration | kein Muster |
| `data/Prioritaetenliste.md` | Doku/Exploration | kein Muster |
| `data/SDD-Howto_de.md` | Doku/Exploration | kein Muster |
| `data/SDD-Howto_en.md` | Doku/Exploration | kein Muster |
| `data/SpecDD_SpecKit_Integration_DE.md` | Doku/Exploration | kein Muster |
| `data/SpecDD_SpecKit_Integration_EN.md` | Doku/Exploration | kein Muster |
| `docs/AI_Workflow_DE.md` | Doku/Exploration | kein Muster |
| `docs/AI_Workflow_EN.md` | Doku/Exploration | kein Muster |
| `docs/README.md` | Doku/Exploration | kein Muster |
| `docs/SDD-Howto_de.md` | Doku/Exploration | kein Muster |
| `docs/SDD-Howto_en.md` | Doku/Exploration | kein Muster |
| `docs/SpecDD_SpecKit_Integration_DE.md` | Doku/Exploration | kein Muster |
| `docs/SpecDD_SpecKit_Integration_EN.md` | Doku/Exploration | kein Muster |
| `docs/architecture/activity_diagram.md` | Doku/Exploration | kein Muster |
| `docs/architecture/bounded_contexts.md` | Doku/Exploration | kein Muster |
| `docs/architecture/class_diagram.md` | Doku/Exploration | kein Muster |
| `docs/architecture/component_diagram.md` | Doku/Exploration | kein Muster |
| `docs/architecture/deployment_diagram.md` | Doku/Exploration | kein Muster |
| `docs/architecture/deployment_view.md` | Doku/Exploration | kein Muster |
| `docs/architecture/development_view.md` | Doku/Exploration | kein Muster |
| `docs/architecture/entity_relationship_diagram.md` | Doku/Exploration | kein Muster |
| `docs/architecture/flowchart.md` | Doku/Exploration | kein Muster |
| `docs/architecture/functional_decomposition.md` | Doku/Exploration | kein Muster |
| `docs/architecture/information_flow.md` | Doku/Exploration | kein Muster |
| `docs/architecture/logical_decomposition.md` | Doku/Exploration | kein Muster |
| `docs/architecture/physical_decomposition.md` | Doku/Exploration | kein Muster |
| `docs/architecture/sequence_diagram.md` | Doku/Exploration | kein Muster |
| `docs/architecture/state_diagram.md` | Doku/Exploration | kein Muster |
| `docs/architecture/use_case_diagram.md` | Doku/Exploration | kein Muster |
| `resources/data/README.md` | Doku/Exploration | kein Muster |

Die Zuordnung ist ein Vorschlag nach festen Mustern; „kein Muster“ heißt Doku/Exploration, nicht „geraten“.

## Schritte

1. **Konfiguration** — Commit `b581ddf`: sdd.config.yaml
2. **Agenten-Dateien** — Commit `680f9ea`: AGENTS.md, CLAUDE.md, GEMINI.md, .github/copilot-instructions.md
3. **Baseline** — Commit `9b72e46`: .sdd/baseline.json, .sdd/adr-lock.json
4. **Bericht** — diese Datei

Baseline: 8 Einträge.

## Konflikte

Keine.

## Archivierung vor dem ersten Release

Kein Feature-Artefakt ist abgeschlossen oder abgelaufen.

## Hinweise

- Ergänzte Feature-Artefakte tragen `status: active`. Längst umgesetzte Features im Release-Vorbereitungs-Commit nach dem Archiv verschieben — `sdd archive` setzt `status: archived`. `status: implemented` ist nur ein Erinnerungsstand und wird bis dahin als Befund gemeldet (SDD-050).
- Die Größenschwelle ist leer: SDD-020/030 verlangen erst dann PRD und Tech Spec, wenn `thresholds.layers` oder `touched_paths` gesetzt sind.
