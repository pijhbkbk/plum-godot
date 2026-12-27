# Plum Godot Coding Standards

[简体中文](CODING_STANDARDS.zh-CN.md) · The Chinese version takes precedence if the two versions differ.

**Version 1.0 candidate · 2026-12-27 · Branch `plum-4.8`**

**Apply the same standard to a name whether it came from upstream, an earlier branch, or today's commit.** Names must describe what the code can demonstrate. Review the entire repository. The scope of a rename depends on who reads the name.

This version supersedes draft 0.1. Section 2 follows Godot’s language conventions. The remaining sections explain how Plum applies and supplements them. It defines how to review and correct code. Adopting it does not change any interface, monitoring policy, test authorization, or CI configuration.

## 1. How to evaluate a name

Answer these four questions in order.

1. **Who determines the spelling?** Check external protocols, published interfaces, and data formats first, then Godot's rules for the language. Code we control follows upstream rules and the additions here. Existing usage in nearby files is only a clue.
2. **What exactly does it mean?** Describe the object, action, or condition in one sentence. Specify units and frames of reference for quantities. For asynchronous results, identify the stage reached. If the name can imply a guarantee that the code does not provide, rename it or separate the concepts.
3. **Who depends on it?** Check declarations, references, string lookups, generated artifacts, existing assets, and callers outside the repository. Resolve gaps in the evidence before renaming. Never guess.
4. **How will we verify the change?** A rename alone must preserve behavior and external contracts. If the logic is also wrong, submit a separate fix with a test that fails before the fix.

**Requirement levels** · “Must” and “must not” define acceptance criteria. “Should” describes the default practice. Explain deviations in review. “May” indicates permission. Examples apply only under the stated conditions.

**Scope** · Review inherited upstream code, existing Plum code, pending branches, upstream updates, in-house engine code, platform layers, build scripts, generators, tests, shaders, examples, and diagnostics. Apply the same review to private tools in their own repositories. Only distributable code and examples belong in the public repository. Inventory third-party originals, generated output, and external identifiers as well. See Section 6 for handling instructions.

**New and existing code** · Symbols introduced, renamed, copied in, or given a new meaning must comply in the current change. An upstream import may retain the original commit if a separate commit in the same integration corrects the issues. Track existing issues whose meaning has not changed in the remediation list. Upstream origin and long-standing use do not justify closing an issue. Address any existing name that misrepresents the behavior under review or distorts a test verdict before integration.

## 2. Follow Godot's conventions

### LANG-1 · C++, Objective-C, and Objective-C++

Engine C++ follows Godot's upstream guidelines. The same guidelines apply to Objective-C and Objective-C++. See Section 6 for externally mandated spellings.

| Identifier | Rule | Examples |
|---|---|---|
| Types, namespaces, enum types | `PascalCase` | `FrameSample`, `ReadbackState` |
| Macros, named constants, enum values | `UPPER_SNAKE_CASE` | `MAX_PENDING_READBACKS`, `READBACK_FAILED` |
| Functions, methods, fields, ordinary variables | `snake_case` | `request_readback`, `pending_readbacks` |
| Method input parameters | `p_` followed by a meaningful name | `p_submission_id`, `const String &p_path` |
| Parameters that return a result | `r_` followed by the result name | `uint64_t &r_elapsed_usec` |
| C++ source and header files we control | Lowercase with underscores, matching stems for paired files | `frame_sample.h`, `frame_sample.cpp` |

- Choose the prefix by the parameter's role in the contract. A read-only reference is still an input. Mutability alone does not make an object passed for manipulation an output. Under Plum’s supplementary convention, if the function reads the old value and returns a new result through the same parameter, use the result prefix and document entry requirements and the value on failure. Separate these roles where practical. Apply the same parameter rules to Plum's free functions.
- Read-only locals computed at runtime still use `snake_case`, as in [Viewport's `title_space`](https://github.com/pijhbkbk/plum-godot/blob/1a6f29dd24829d8ed14686d484623a06529f9ff1/scene/main/viewport.cpp#L394). Checkers must not apply uppercase rules to every `const` declaration.
- Review selectors, local parameter names, and instance variables separately. Preserve AppKit selectors such as `drawRect:` and `setFrameSize:`. Local parameter names are independent of the selector. A `.mm` extension gives our methods no blanket exemption.
- Use a single leading underscore where the language or Godot specifies it for callbacks, internal methods, or virtual methods. Do not prefix all private C++ fields. Do not invent prefixes for types or authorship.

### LANG-2 · Scripts, shaders, and build tools

| Scope | Convention |
|---|---|
| GDScript | Use `snake_case` for files, variables, functions, and signals. Use `PascalCase` for classes, nodes, and enum types. Prefix private variables, private methods, and virtual methods that users must override with one underscore. Use the past tense for new signals to describe events that have occurred, such as `readback_completed`. |
| GDScript special cases | Use singular enum names and uppercase with underscores for enum members and constants. Put each enum member on its own line. Class references such as `const FrameSample = preload("res://frame_sample.gd")` follow type naming. Preserve existing engine signal and callback names. |
| Godot shaders | Use `snake_case` for variables and functions, uppercase with underscores for constants and custom preprocessor macros, `rgba` for color components, and `xyzw` for other vectors. Respect contracts for built-ins, material parameters, and shader entry points. Other shading languages follow their backend conventions. |
| C# | Use `PascalCase` for namespaces, types, methods, properties, constants, and events, `camelCase` for parameters and locals, and `_camelCase` for private fields. Prefix interfaces with `I`. Delegate names marked with `[Signal]` end in `EventHandler`. Keep engine-mandated override names. |
| Python and SCons | Use the repository's Ruff configuration. Plum also requires `PascalCase` for classes, `snake_case` for our modules, functions, and variables, and uppercase with underscores for named constants. Specify input and output types on cross-module interfaces. Preserve `SConstruct`, `SCsub`, and framework entry points. |
| Other languages, platforms, and C interfaces | Consult the relevant upstream language guidelines, build conventions, and platform contracts first. Where no written rule exists, document the module's convention and apply Section 3. Do not impose C++ parameter prefixes across other languages. |

### LANG-3 · Layout and maintainability

- Stay within Godot's supported C++17 subset. Use Godot containers, strings, and error handling. Follow upstream restrictions on the STL, exceptions, `auto`, and lambdas. Guard headers with `#pragma once`. Place pointer and reference symbols next to the variable name.
- Include the implementation file's own declaration header first, followed by its compatibility header if needed. Group engine and external headers separately after those. Follow the repository's `.editorconfig`, `.clang-format`, and language-specific settings. Do not change repository-wide formatting settings for a batch of renames.
- Use clear English identifiers. Follow upstream practice in engine source comments. Write complete English sentences that explain reasons, preconditions, ownership, and boundaries. Update class reference XML alongside public scripting APIs. Correct misleading names even when a comment explains them.
- Make renames, formatting, behavior fixes, performance improvements, and generated changes easy to distinguish in the diff. Keep declarations, implementations, and call sites that must change together in one buildable commit. Update generated artifacts with their sources as required by the repository and explain them separately.

## 3. Plum's semantic requirements

This section governs meaning. Use the spelling conventions for each language in Section 2.

### NAME-1 · Vocabulary and scope

Prefer full words. Keep abbreviations only where expansion makes the name harder to read or the domain has a clear convention, as with `GPU`, `CPU`, `RID`, and `API`. Use the same root word for the same concept within a module. Do not distinguish unrelated concepts by appending numbers to the same word. Check existing types, interfaces, and documentation before introducing a term. Expand abbreviations with multiple plausible meanings.

Local loop indices such as `i`, coordinates such as `x`, matrix indices, and standard mathematical symbols are acceptable. Names that cross function, thread, frame, or file boundaries must make their role clear to the reader. Never rely on `tmp2`, `flag`, `ret`, `data_new`, or a task number alone to distinguish concepts. Omit information already clear from the enclosing scope, as in the `FrameSample` member `interval_usec`. Keep the full call chain out of the name.

| Related names | Meanings, in order | Common pitfall |
|---|---|---|
| `submission_id`, `slot_index`, `slot_generation` | Submission identity, slot index, generation of a reused slot | Different submissions can use the same index over time |
| `pending_readbacks`, `pending_readback_count`, `readback_capacity` | Collection, current count, maximum number it can hold | Reserved capacity does not imply any elements exist |
| `requested_size`, `applied_size`, `observed_size` | Caller intent, successfully applied value, actual reading | A cached request does not prove the device applied it |
| `source_event_id`, `receipt_id` | Original event, individual delivery | Multiple deliveries of one event must count as one event |

### NAME-2 · Verbs must match observable effects

- Use verbs such as `get`, `find`, `is`, and `has` for queries. New queries must not silently consume queue entries, clear flags, start work, or wait indefinitely. Document any potential allocation, blocking, or callback invocation.
- Use `take`, `pop`, or `consume` for consumption, `request` for a request, `enqueue` for queuing, and `submit` for actual submission. Sending a request alone does not justify `complete`. Marking content invalid alone does not justify `redraw`. Preserve upstream terms with well-defined contracts.
- A `try_` operation must specify how it reports failure, whether it can make partial changes, and whether outputs remain valid. Callers may assume it will not block only when the contract and implementation both guarantee this.
- Distinguish acceptance, submission, termination, success, CPU readability, and delivery in asynchronous operations. A name may promise only the stage reached. Represent the states the protocol needs. Never collapse all stages into a single `done` flag.

### NAME-3 · Booleans and states

A boolean must express a proposition that can be evaluated as true or false. Use `is` for current state, `has` for possession or existence, `can` for capability, `should` for a policy decision, and `needs` for pending work where appropriate. No prefix is mandatory for every field. Natural property names such as `one_shot` are valid.

Avoid double negatives. Name independent conditions separately. Prefer enums for mutually exclusive states. If unknown, not run, and failed outcomes require different handling, do not encode all three as `false` or `0`. Specify who writes each state, when it clears, and whether a failed operation can be retried.

### NAME-4 · Quantities, space, and time

| Question | Examples | Required detail |
|---|---|---|
| Which clock and instant? | `received_monotonic_ns`, `source_unix_time_ns` | Clock, origin, and capture point. Never subtract timestamps from different clock domains directly |
| Duration or absolute deadline? | `timeout_usec`, `deadline_usec`, `elapsed_usec` | Record budget, deadline, and elapsed time separately. Retrying a wait must not silently reset the overall deadline |
| Which unit and coordinate system? | `window_size_points`, `drawable_size_pixels`, `canvas_to_viewport` | Points and pixels, local and global space, transform direction. Identify where rounding and scaling occur |
| Which range and endpoints? | `progress_fraction`, `progress_percent`, `end_index_exclusive` | The first two expect 0–1 and 0–100 respectively. Distinguish expected ranges from enforced bounds. The third excludes the endpoint |
| What subject and denominator? | `process_cpu_ms_per_frame`, `window_server_cpu_ms_per_s`, `peak_rss_bytes` | Process scope, frame definition, wall-clock interval, peak measurement window, and sampling method |

Prefer expressing units through types and immediate scope. Add qualifiers wherever ambiguity remains. Use one spelling per interface. Specify whether out-of-range inputs are accepted, rejected, or clamped. Follow module conventions such as `usec` and `msec` inside the engine. Preserve `_us` and `_ms` in existing data protocols and convert explicitly at boundaries. A unit change requires updating the conversion and tests. Changing a suffix alone is insufficient.

### NAME-5 · Concurrency, resources, and errors

For objects shared across threads or frames, specify ownership, permitted threads, submission identity, release conditions, and how to handle late callbacks. Enforce lifetimes through types or state. Words such as `safe`, `atomic`, and `ready` cannot establish these properties.

Define stable failure reasons and identify which outputs remain usable. Distinguish work already submitted before failure, resources still in flight, and requests never accepted. A wait timeout alone does not establish device cancellation or permit resource reuse. Cover at least failure, shutdown, reentrancy, out-of-order completion, late callbacks, duplicate callbacks, and the absence of a next frame wherever applicable.

## 4. Three examples from the codebase

### CASE-1 · One feature can have several valid names

In [Timer's implementation and bindings](https://github.com/pijhbkbk/plum-godot/blob/1a6f29dd24829d8ed14686d484623a06529f9ff1/scene/main/timer.cpp#L103-L243), the C++ parameter is `p_one_shot`, the bound argument is `enable`, the property is `one_shot`, and the query is `is_one_shot()`. Each serves a different caller. Giving them all the same spelling would blur the distinctions between implementation, binding, and property.

A change may rename only the implementation parameter. Verify that the generated binding output is unchanged. Never infer and rewrite `D_METHOD` strings automatically from parameter names. Check C# named arguments. Keep the existing signal name `timeout`.

### CASE-2 · One counterexample can rule out an intuitive rename

In [the pinned snapshot of PR #8](https://github.com/pijhbkbk/plum-godot/blob/9dd21a4383fb20495ed850e7ec310fff491cd11d/platform/macos/godot_progress_view.mm#L35-L95), drawing clears `pr_dirty` on entry. Subsequent changes can set it again. The `needsDockDisplay` query accounts for both this flag and the indeterminate progress animation. The [call site](https://github.com/pijhbkbk/plum-godot/blob/9dd21a4383fb20495ed850e7ec310fff491cd11d/platform/macos/display_server_macos.mm#L3373-L3376) requests a display update based on the combined condition.

| Invalidation pending | Indeterminate animation active | Redraw needed |
|---|---|---|
| No | No | No |
| Yes | No | Yes |
| No | Yes | Yes |
| Yes | Yes | Yes |

Row three shows that a redraw may still be necessary when the flag is clear. A candidate field name is `has_pending_dock_invalidation`. Only the combined query expresses `needs_dock_redraw`. Check dynamic calls before renaming the selector. Apply the same review to the inherited `pr_state` and consider `progress_state`. Verify the coordinate units of `pr_offset` first.

### CASE-3 · Expected input and enforced bounds

The [DisplayServer contract](https://github.com/pijhbkbk/plum-godot/blob/1a6f29dd24829d8ed14686d484623a06529f9ff1/doc/classes/DisplayServer.xml#L2642-L2652) expects a progress value between 0 and 1. The [macOS forwarding code](https://github.com/pijhbkbk/plum-godot/blob/1a6f29dd24829d8ed14686d484623a06529f9ff1/platform/macos/display_server_macos.mm#L2772-L2783) and [view assignment](https://github.com/pijhbkbk/plum-godot/blob/1a6f29dd24829d8ed14686d484623a06529f9ff1/platform/macos/godot_progress_view.mm#L43-L45) do not clamp values on this path. The inherited field `pr_value` is a candidate for renaming to `progress_fraction`. Calling it `clamped_progress_fraction` would imply that the implementation has already enforced the bounds. Do not add clamping in a rename-only commit. These examples rely on pinned source code. They make no changes to the PR and no claims about behavior observed on hardware.

## 5. Diagnostics, testing, and performance tools

The examples of specific actions in this section refer to the current macOS Metal test protocol. Other tools follow their own approved policies.

### DIAG-1 · Separate observations, decisions, and actions

- Keep the original message, source process and its generation, subsystem, category, level, and timestamp in separate fields. Store normalized values separately. Never rewrite external identifiers to fit internal naming rules. Store raw material locally in accordance with privacy requirements.
- Each decision must be traceable to the source event, rule version, matched field, matching text or position, other evidence in the event, and reason for the decision. Record the scope and action actually taken separately. Always identify the failed check, even when recording a generic exception type.
- Use the same version of the rules for live and archived copies of the same input. Recompute results independently from raw inputs and frozen expectations. Persist the first critical failure reliably before doing other work. Complete essential cleanup before generating optional explanations. Retain receipts from every channel and the evidence used to deduplicate events.
- Use broad matches only to find candidates. Never declare a fault solely by concatenating fields or matching two substrings an arbitrary distance apart. Check complete fault terms and known compound names. Check each strong signal in the event. Never exempt an entire record based on its process, level, or the presence of an ordinary word.

**Minimum synthetic regression coverage** · Fix the source, level, message, and expected action for each case. The table describes the intended meaning. Follow the approved protocol when running the tests.

| Input or scenario | Verifiable expectation |
|---|---|
| Ordinary `gpuRole Default` messages, including reversed order and line breaks, or a message containing only `GPU change` or `Metal preset` | Incidental matches for `gpu`, `fault`, `hang`, or `reset` within words do not establish a fault |
| `GPU fault`, `GPUFault`, or `MTLCommandBufferErrorDomain` in a fault context | Preserve the full event name and source. Apply the approved rules. Simple word boundaries must not cause missed detections |
| Ordinary text followed by a genuine `GPU reset` or a separate `dropped 12 messages` warning | Detect the graphics fault or loss of monitoring data respectively. Earlier words must not conceal later evidence |
| A Core Animation Cursor event at Error or Fault level from a verified WindowServer process, including an empty message | Retain the approved Level 1 protection |
| Multiple receipts for one event, or blocked generation of an optional explanation | Keep receipts traceable, count the event once, and preserve the first failure and essential cleanup |

### DIAG-2 · Measure what the name promises

- For each test, record the role, commit or combined tree, build digest, parameters, device, driver, renderer, scene, workload, and order. Charts may abbreviate names. Machine-readable records must identify the exact versions tested.
- Record system protection, sample validity, functional correctness, and performance differences separately. Use per-process CPU peaks for observation only. Process totals already include the main thread. Report WindowServer separately. Never subtract system process usage from frame times.
- Distinguish application callbacks, command submission, GPU completion, and display presentation. Do not use `presented_frame_count` without evidence of presentation. Specify the measurement interval, warm-up, missing data, invalid pairs and their causes, P95/P99 and 1% Low algorithms, and long-frame threshold. Retain all valid samples, including unfavorable results.
- Compare the baseline and candidate under the same workload. Separate diagnostic instrumentation from formal timing runs. Report source inspection, offline test doubles, native compilation and linking, execution in the actual engine, and testing on the target platform separately. Use `NOT_RUN` for unexecuted tests and `UNKNOWN` when evidence cannot establish attribution. Never enter zero for unavailable data.
- A rename must preserve log subscriptions, protection thresholds, event classifications, stop actions, test budgets, and metric definitions. Submit protocol changes separately and compare replays under the old and new rules.

## 6. Choose the change based on who uses the name

Apply all relevant requirements when a symbol spans multiple categories. A `private` declaration, a leading underscore, or a repository search with no matches cannot establish that a name has no external consumers.

| Category | Scope | Action and minimum verification |
|---|---|---|
| `LOCAL` Local | Used in one scope with no reflection, macro stringification, or external mapping | Rename the symbol. Check scope, shadowing, captures, and type resolution. Compile or parse the affected units and run the relevant tests |
| `INTERNAL` Shared internally | Used across files, modules, platforms, or code generation steps and verified to have no public consumers | Update declarations, implementations, and all uses together. Check conditional compilation, virtual dispatch, linking, dynamic lookup, and relevant configurations. Compare externally visible interfaces for unexpected changes |
| `CONTRACT` Observable contract | Script bindings, extensions, dynamic lookup, assets, networking, command-line options, data columns, or other existing callers | Preserve published spellings on the 4.8 compatibility branch. Improve internal names and map them explicitly. Propose any migration separately, covering compatibility entry points, deprecation period, reading and writing legacy data, failure handling, and rollback |
| `EXTERNAL` External or derived | Platform protocols, vendor originals, generated output, or deliberately preserved historical inputs and counterexamples | Verify the origin and required spelling. Limit changes to adapters we control, generator sources, or upstream patches. Rebuild and compare. Keep old inputs intact and add new cases separately |

**Required checks for uses of a name**

- **C++ bindings and extensions.** Check `ClassDB`, `D_METHOD`, `ADD_PROPERTY`, `ADD_SIGNAL`, enums, `StringName`, virtual methods, macro expansions, and XML documentation. Compare the scripting API, generated C# interfaces, GDExtension interfaces, and behavior of existing extensions as applicable.
- **Dynamic references and resources.** Check `call`, `Callable`, signal connections, `NodePath`, animation tracks, nodes, groups, RPCs, project settings, input actions, import and export options, and keys in resources and saved games. Even case-only path changes require checking Git's recorded paths and testing on case-sensitive platforms.
- **Platforms and tools.** Check Objective-C selectors, protocols, lookup by name, shader parameters, script entry points, configuration, environment variables, command-line arguments, JSON, CSV headers, and tools that recompute historical results.
- **Third-party and generated code.** Determine provenance independently of directory layout. Do not reformat vendor code for consistency. Correct generated output by fixing the generator or source definitions. If the vendor implementation must change, isolate the smallest possible patch and retain the original source reference, license, and reproducible diff.

**Compatibility tests** · For assets, create a minimal example in the old version with nondefault values, signal connections, and paths that resolve to real references. Load it in the candidate, read the values, exercise the calls, save a copy, reopen it, and verify the results. Test the promised rollback path with the old reader or by restoring a backup. For extensions, exercise calls through an applicable prebuilt legacy binary. For data columns, recompute results from frozen legacy inputs. Handle conflicts explicitly when old and new fields coexist. Opening a file alone cannot establish compatibility.

## 7. Repository-wide review and remediation in batches

### AUDIT-1 · Inventory the repository before reviewing changes

1. Pin the repository, branch, commit, and tree. For each unmerged proposal, record its pinned HEAD and baseline separately. Identify combined test trees independently. Exclude proposal-only symbols from the current inventory of the main branch.
2. Use the full list of tracked files as the starting count. Classify files by provenance, language, module, and target platform. Record submodule versions separately. Explain every skipped item. Include third-party files, generated output, and non-code assets in the inventory.
3. Scan all source files we control and all consumers of names. Use syntax trees or symbol indexes for declarations and references. Supplement them with text searches for strings, documentation, and generator inputs. Verify meaning manually. Mark gaps caused by missing compiler flags, unavailable platforms, or parser failures as uncovered.
4. For each candidate name, read its definition, all writes, reads, resets, and error paths. Give at least one scenario that distinguishes the old name from the proposed one, or identify the specific upstream rule violated. Tool matches only flag items for review.
5. First address names that can mislead readers about resource release, error detection, unit conversion, or data interpretation. Resolve ambiguity across modules next, then clean up local spellings. Each batch must cover one module or a related set of symbols and support independent verification and rollback. Large-scale remediation is allowed. Indiscriminate text replacement is prohibited.

### AUDIT-2 · Assign every finding a status

Record the pinned version, path and line number, qualified symbol, origin, applicable rule, actual meaning, evidence, risk category, proposed name, callers, disposition, responsible module, verification, and rollback. When a location changes between versions, locate the symbol again by its declaration and context. Never use a line number as the sole identifier.

| Status | When to use it |
|---|---|
| `OPEN` | A confirmed violation remains unfixed. State the next step |
| `NEEDS_EVIDENCE` | Scope, units, contracts, or verification remain uncertain. Specify the missing evidence and how to obtain it |
| `FIXED` | The specified candidate contains the change and all required checks have actually passed. Record merge status separately |
| `PRESERVED` | A specific protocol, compatibility requirement, source constraint, or counterexample justifies retaining that spelling at that location. Record the basis and when to review it again |
| `DISMISSED` | The flagged name demonstrably complies with the applicable rule. Give the reason |

**Report coverage and remediation rates separately.** Count one pinned snapshot at a time. Never credit a branch with fixes it does not contain. Classify each file as reviewed, partially reviewed, unreviewed, or not applicable. The categories are mutually exclusive. These counts must sum to the total file count. Count a file as reviewed only after completing all applicable semantic checks. A successful scan alone is insufficient. Divide reviewed files by all applicable files to calculate coverage. For confirmed issues eligible for correction, calculate the remediation rate as `FIXED / (FIXED + OPEN)`. Report pending evidence, preserved names, and false positives separately. Use `N/A` for a zero denominator. Do not declare the repository review complete while any finding needs evidence or any file remains partially reviewed or unreviewed. Claim compliance for a snapshot only after completing its review, resolving all confirmed violations and justifying all preserved names.

### AUDIT-3 · Pre-commit checks and rollback

- Compare the baseline and candidate using the same version of the rules. Block the change for any new violation, contradictory names for the same concept, unsupported exemption, or unverified compatibility change. Unrelated existing issues must not block all development. Track the repository backlog separately.
- Run tools in an isolated copy. The repository's manual `clangd-tidy` hook passes `--fix`, and the Ruff configuration enables `fix`. For a read-only audit, explicitly disable writes and verify the working tree. Never change global checks or update existing negative controls to raise pass rates.
- The current `.clang-tidy` naming checks focus on parameters. The Linux file filters omit some macOS, Metal, and Objective-C++ files. Ruff's current rules do not enable the full set of naming checks. Report native configuration coverage and manual review coverage separately. Never report a CI pass if CI did not run.
- Revert the batch's individual commits in reverse dependency order, preserving unrelated work. Verify the original names, legacy bindings, legacy data, and minimal test cases. If new-format data has already been written, first verify a compatible reader or restore a copy. Never use a destructive repository-wide reset for rollback.

## 8. Review acceptance criteria

For a change or remediation batch, each item may refer to existing evidence. Explain any item marked not applicable. Limit checks to the change and its actual effects.

- [ ] Identify the version, origin, languages, visibility, and applicable rules. Apply the same standard to existing and new code.
- [ ] Verify that names match the implementation. Check units, direction, boolean conditions, failure paths, lifetimes, and observable side effects.
- [ ] Check static and dynamic consumers. Justify every retained legacy spelling. Keep ambiguity from spreading to new code.
- [ ] Confirm that renames alone preserve behavior. Keep counterexamples that reproduce each separate behavior defect before its fix. Do not weaken test expectations.
- [ ] List the platforms and tools actually used and the results obtained. Identify unexecuted tests, coverage gaps, compatibility risks, and rollback steps.
- [ ] Follow the root `AGENTS.md` requirements for tools, project isolation, licensing, attribution, and testing. Exclude private games, actual field logs, signing material, and run authorizations from public material.

## References and versions

- Godot's official [C++ guidelines](https://contributing.godotengine.org/en/latest/development/engine/cpp_usage_guidelines.html), [guidelines for other languages](https://contributing.godotengine.org/en/latest/development/engine/other_languages.html), and [compatibility guidelines](https://contributing.godotengine.org/en/latest/development/engine/compatibility.html).
- Godot 4.8 documentation for [GDScript](https://docs.godotengine.org/en/4.8/tutorials/scripting/gdscript/gdscript_styleguide.html), [C#](https://docs.godotengine.org/en/4.8/tutorials/scripting/c_sharp/c_sharp_style_guide.html), [C# signals](https://docs.godotengine.org/en/4.8/tutorials/scripting/c_sharp/diagnostics/GD0201.html), [shaders](https://docs.godotengine.org/en/4.8/tutorials/shaders/shaders_style_guide.html), and [TSCN](https://docs.godotengine.org/en/4.8/engine_details/file_formats/tscn.html).
- The [Plum integration snapshot](https://github.com/pijhbkbk/plum-godot/tree/1a6f29dd24829d8ed14686d484623a06529f9ff1) checked for this document includes `AGENTS.md`, `CONTRIBUTING.md`, `.editorconfig`, `.clang-format`, `.clang-tidy`, `.pre-commit-config.yaml`, `pyproject.toml`, and `.github/changed_files.yml`. Section 4 pins the proposal example separately.
- When upstream documentation changes, check the target branch and version differences before updating these standards and tests. Plum's additional semantic requirements, risk categories, review process, and acceptance criteria are project-specific.
