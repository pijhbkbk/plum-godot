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
