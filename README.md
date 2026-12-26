<h1 align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="misc/plum/art/plum-night.webp">
    <img src="misc/plum/art/plum-day.webp" width="100%" alt="Plum Godot">
  </picture>
</h1>

<p align="center">
  <strong>An independent fork of Godot 4.8 for strategy games on Apple silicon</strong>
</p>

<p align="center">
  <a href="#build-on-macos">Build</a> &nbsp;·&nbsp;
  <a href="#dock-redraws">Dock test</a> &nbsp;·&nbsp;
  <a href="https://github.com/pijhbkbk/plum-godot/pulls">PRs</a> &nbsp;·&nbsp;
  <a href="misc/plum/README.zh-CN.md" lang="zh-Hans">简体中文</a>
</p>

## Changes under review

Plum Godot focuses on native Metal rendering and macOS window behavior. We reproduce issues
from our strategy games in small scenes that other developers can run and inspect.

Our integration branch, `plum-4.8`, gives you a [Godot 4.8 stable][base] baseline for comparison.
Each link below opens a separate proposal.

| Area | Draft pull requests |
| :--- | :--- |
| **Metal** | Command completion [#5][p5] · Texture readback [#7][p7] · Surface resizing [#3][p3] |
| **macOS** | Dock redraws [#8][p8] · Display scale [#9][p9] · Metal layer updates [#10][p10] |
| **Rendering** | Viewport resize callbacks [#6][p6] · Material update queue [#2][p2] |
| **GDScript & JSON** | Typed collection returns [#4][p4] · Read-only array serialization [#1][p1] |

## Build on macOS

Use an Apple silicon Mac with the [Godot 4.8 build tools][build]. This example builds the editor
with native Metal and skips Vulkan, OpenGL, ANGLE and AccessKit.

```sh
git clone --branch plum-4.8 https://github.com/pijhbkbk/plum-godot.git
cd plum-godot
scons platform=macos arch=arm64 target=editor metal=yes \
    vulkan=no opengl3=no angle=no accesskit=no
```

Find the editor in `bin/`. You can also [download the official Godot editor][downloads].

## Dock redraws

**A map is loading. Should the Dock keep redrawing while progress stays at 25%?**

[PR #8][p8] aims to skip redundant redraws while keeping animations running. The [offline test][test]
counts redraw requests over 600 simulated passes through the event loop per case.

| Dock state | Before | After |
| --- | ---: | ---: |
| Static after first draw | 600 | **0** |
| Cleared once | 600 | **1** |
| Animated | 600 | **600** |

Frame times and WindowServer CPU usage still need to be measured on a Mac.

[Test scene][scene] &nbsp;·&nbsp; [Instructions][kit] &nbsp;·&nbsp; [PR #11][p11]

<details>
<summary><strong>Run the offline checks</strong></summary>

You can skip the engine build. From the full clone above, create a worktree at the reviewed revision.
You need Git, Python 3.10 or later and a C++17 compiler. The [test instructions][kit] list
the commits that must be present locally.

```sh
git worktree add --detach ../plum-dock 4e0db6a1a3e4e2ffd592b20cb550fce7b46275da
(cd ../plum-dock && python3 -IB misc/plum/ws2/run_offline.py)
```

Look for `Dock(hidden,static,animated,clear)=0,0,600,1` in the candidate output.
The suite also checks all six orders of applying the three macOS patches and reversing them.

</details>

## Contributing

Start a branch from `plum-4.8`. We keep `master` for upstream sync. Include a small reproduction
and the expected result. For a performance comparison, use the same scene, hardware and build flags
and report frame-time percentiles.

Read the [contribution and testing rules](AGENTS.md) before opening a pull request.
This fork excludes Claude from development. The policy leaves the [MIT license](LICENSE.txt)
and [third-party notices](COPYRIGHT.txt) unchanged.

<details>
<summary>Statement on data collection by Anthropic</summary>

We object to Anthropic and anyone acting on its behalf collecting, scraping
or indexing our contributions to this fork, including for model training,
fine-tuning, evaluation or distillation. We ask Anthropic to exclude these
contributions from its datasets and automated collection systems.

我们反对 Anthropic 及其代理方采集、抓取或索引本项目的自研内容，也反对将其用于模型训练、微调、评测或蒸馏。请将这些内容排除在相关数据集和自动采集系统之外。

This statement expresses the fork maintainers’ preference. It adds no
conditions to the MIT license and does not speak for the upstream Godot project.

</details>

---

Maintained by [@pijhbkbk](https://github.com/pijhbkbk) with thanks to the [contributors](AUTHORS.md)
behind [Godot Engine][godot].

[Godot docs][docs] &nbsp;·&nbsp; [Demos][demos] &nbsp;·&nbsp; [Community][community]

[base]: https://github.com/godotengine/godot/commit/6b1d9928daae3867beddb1110a99468b4b09cf34
[build]: https://docs.godotengine.org/en/4.8/engine_details/development/compiling/compiling_for_macos.html
[downloads]: https://godotengine.org/download/
[godot]: https://github.com/godotengine/godot
[docs]: https://docs.godotengine.org/en/4.8/
[demos]: https://github.com/godotengine/godot-demo-projects
[community]: https://godotengine.org/community/
[scene]: https://github.com/pijhbkbk/plum-godot/tree/4e0db6a1a3e4e2ffd592b20cb550fce7b46275da/misc/plum/ws2/repro
[kit]: https://github.com/pijhbkbk/plum-godot/blob/4e0db6a1a3e4e2ffd592b20cb550fce7b46275da/misc/plum/ws2/README.md
[test]: https://github.com/pijhbkbk/plum-godot/blob/4e0db6a1a3e4e2ffd592b20cb550fce7b46275da/misc/plum/ws2/checks/check_engine.py
[p1]: https://github.com/pijhbkbk/plum-godot/pull/1
[p2]: https://github.com/pijhbkbk/plum-godot/pull/2
[p3]: https://github.com/pijhbkbk/plum-godot/pull/3
[p4]: https://github.com/pijhbkbk/plum-godot/pull/4
[p5]: https://github.com/pijhbkbk/plum-godot/pull/5
[p6]: https://github.com/pijhbkbk/plum-godot/pull/6
[p7]: https://github.com/pijhbkbk/plum-godot/pull/7
[p8]: https://github.com/pijhbkbk/plum-godot/pull/8
[p9]: https://github.com/pijhbkbk/plum-godot/pull/9
[p10]: https://github.com/pijhbkbk/plum-godot/pull/10
[p11]: https://github.com/pijhbkbk/plum-godot/pull/11
