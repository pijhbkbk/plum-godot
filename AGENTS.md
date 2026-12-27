# Plum Godot development

Use `plum-4.8` as the integration branch. Start experiments on a separate branch
and keep changes to the engine independent of any game project.

## Tool policy

Do not use Claude, Claude Code or a Claude-backed agent for development,
code review, tests or automation in this fork. This includes indirect use through
an editor, a model router or a CI workflow. If a tool selects a model automatically,
choose an allowed model explicitly before giving it project work.

This rule governs contributions to this fork. It does not restrict rights
granted under the MIT license.

## Testing engine changes

- Record the upstream revision, the reproduction steps and the expected behavior.
- Compare the baseline and the candidate with the same scene, build flags and hardware.
- For Metal or macOS window changes, record the active driver and renderer on a Mac.
  Headless checks can test logic but cannot verify GPU output or window transitions.
- For performance changes, include frame-time percentiles and the test workload.
- Credit upstream patches with a link and commit ID. Keep license notices intact.
- Use a small, distributable test project for reproductions. Keep private game
  sources, assets, saves, signing material and local diagnostics out of this repository.

## Coding standards

Read the [coding standards](misc/plum/CODING_STANDARDS.md) or the
[Chinese edition](misc/plum/CODING_STANDARDS.zh-CN.md) before writing or reviewing code.
Apply these requirements equally to inherited Godot code, Plum changes and upstream imports.

- Follow Godot's rules for each language. In engine C++, use PascalCase for types and namespaces,
  UPPER_SNAKE_CASE for named constants and macros, and snake_case for ordinary identifiers.
  Prefix input parameters with p_ and result parameters with r_ according to their role.
- Prefer full, unambiguous words. Describe the actual state, operation, unit, clock and coordinate
  space where relevant. Distinguish requests, submission, completion, CPU visibility and delivery.
- Resolve new violations in the change. Review existing names by the same standard, track unresolved
  findings explicitly and correct confirmed violations in independently verifiable batches.
- Rename by symbol. Check declarations, callers, macros, conditional builds, dynamic lookups and
  generated bindings. Preserve published APIs, ABI, asset keys, data formats, platform contracts
  and intentional test inputs. Fix generator sources and keep vendor originals intact.
- Keep renames separate from behavior changes. Compare affected interfaces and run relevant tests.
  Report the exact revision, coverage gaps, remaining names, unrun checks and rollback steps.
