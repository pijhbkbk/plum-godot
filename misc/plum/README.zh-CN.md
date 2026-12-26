<h1 align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="art/plum-night.webp">
    <img src="art/plum-day.webp" width="100%" alt="Plum Godot">
  </picture>
</h1>

<p align="center">
  <strong>基于 Godot 4.8 的独立分支，专注于 Apple 芯片上的策略游戏开发</strong>
</p>

<p align="center">
  <a href="#在-macos-上编译">编译</a> &nbsp;·&nbsp;
  <a href="#dock-重绘实验">Dock 实验</a> &nbsp;·&nbsp;
  <a href="https://github.com/pijhbkbk/plum-godot/pulls">PR</a> &nbsp;·&nbsp;
  <a href="../../README.md" lang="en">English</a>
</p>

## 正在评审的改动

Plum Godot 专注于原生 Metal 渲染和 macOS 窗口管理。我们把策略游戏开发中遇到的问题做成独立的测试场景，方便其他开发者复现和验证。

`plum-4.8` 基于 [Godot 4.8 稳定版][base]，可作为测试基准。下列改动仍在各自的草稿 PR 中。

| 模块 | 草稿 PR |
| :--- | :--- |
| **Metal** | GPU 指令完成状态 [#5][p5] · 纹理回读 [#7][p7] · 渲染表面尺寸调整 [#3][p3] |
| **macOS** | Dock 重绘 [#8][p8] · 显示缩放比例 [#9][p9] · Metal 图层更新 [#10][p10] |
| **渲染** | 视口尺寸变化时的回调顺序 [#6][p6] · 材质更新队列 [#2][p2] |
| **GDScript 与 JSON** | 带类型集合的返回值检查 [#4][p4] · 只读数组序列化 [#1][p1] |

## 在 macOS 上编译

在搭载 Apple 芯片的 Mac 上准备好 [Godot 4.8 编译工具][build]。
下面的命令使用原生 Metal 编译编辑器，关闭 Vulkan、OpenGL、ANGLE 和 AccessKit。

```sh
git clone --branch plum-4.8 https://github.com/pijhbkbk/plum-godot.git
cd plum-godot
scons platform=macos arch=arm64 target=editor metal=yes \
    vulkan=no opengl3=no angle=no accesskit=no
```

编译完成后，编辑器可执行文件在 `bin/` 目录下。上游官方版本可在 [Godot 下载页][downloads]获取。

## Dock 重绘实验

**地图加载进度停在 25% 时，Dock 图标上的进度条需要反复重绘吗？**

[PR #8][p8] 尝试在进度不变时跳过重复的重绘请求，同时保留动画更新。
我们在[离线测试][test]中为每种情形模拟了 600 次事件循环，记录重绘请求的次数。

| 进度条状态 | 改动前 | 改动后 |
| --- | ---: | ---: |
| 首次绘制后保持不变 | 600 | **0** |
| 清除一次进度条 | 600 | **1** |
| 持续播放动画 | 600 | **600** |

帧时间和 WindowServer 的 CPU 占用仍需在 Mac 上实测。

[独立复现场景][scene] &nbsp;·&nbsp; [测试说明][kit] &nbsp;·&nbsp; [查看 PR #11][p11]

<details>
<summary><strong>运行离线检查</strong></summary>

无需编译引擎。在完整克隆的仓库根目录下，用评审时的提交创建独立工作树。
运行前请准备 Git、Python 3.10 或更高版本，以及支持 C++17 的编译器，并核对本地是否有[测试说明][kit]中列出的提交。

```sh
git worktree add --detach ../plum-dock 4e0db6a1a3e4e2ffd592b20cb550fce7b46275da
(cd ../plum-dock && python3 -IB misc/plum/ws2/run_offline.py)
```

候选版本应输出 `Dock(hidden,static,animated,clear)=0,0,600,1`。
脚本还会按全部六种顺序应用三项 macOS 补丁，并检查撤销后能否恢复原始文件。

</details>

## 参与开发

请从 `plum-4.8` 创建工作分支。`master` 用于同步上游。提交时请提供最小复现场景和预期结果。
比较性能时，请使用相同的场景、硬件与编译参数，并报告帧时间分位数。

提交 PR 前请阅读[开发与测试规则](../../AGENTS.md)。
本分支禁止使用 Claude 参与开发。这项协作规则不改变 [MIT 许可证](../../LICENSE.txt)或[第三方许可声明](../../COPYRIGHT.txt)。

<details>
<summary>关于 Anthropic 数据采集的声明</summary>

We object to Anthropic and anyone acting on its behalf collecting, scraping
or indexing our contributions to this fork, including for model training,
fine-tuning, evaluation or distillation. We ask Anthropic to exclude these
contributions from its datasets and automated collection systems.

我们反对 Anthropic 及其代理方采集、抓取或索引本项目的自研内容，也反对将其用于模型训练、微调、评测或蒸馏。请将这些内容排除在相关数据集和自动采集系统之外。

This statement expresses the fork maintainers’ preference. It adds no
conditions to the MIT license and does not speak for the upstream Godot project.

</details>

---

Plum Godot 由 [@pijhbkbk](https://github.com/pijhbkbk) 独立维护。感谢上游 [Godot Engine][godot] 的
[贡献者](../../AUTHORS.md)。

[Godot 4.8 文档][docs] &nbsp;·&nbsp; [示例项目][demos] &nbsp;·&nbsp; [开发者社区][community]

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
