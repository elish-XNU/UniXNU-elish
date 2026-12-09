# Night notes

## H1: Turnip 内存类型差异来自 Mesa pin？
- 预期事实：ac02db9c 与 f8827efa 的 Mesa pin/patch 若不同，则同 pin 重建不可行。
- 推翻条件：两者 pin、source_diff、extra_sources 全部相同。
- 结果：pin 都是 `85fda3b36405bcaea8bffc64aa4f2651dc90770d`；`source_diff_sha256` 与四个 extra_sources 哈希完全相同；仅 `build_script_sha256` 不同（base `655c3885…`，当前 `97ae7fcf…`）。**H1 被推翻**。

## 结论（离线）
- 同 pin 重建是可行的，但当前脚本产出的是 `f8827efa`（不含 cached），不是 `ac02db9c`。
- `ac02db9c` 的旧构建脚本 `655c3885…` 不在 git 历史里，已丢失；无法按同 pin 精确复现它。
- 两个二进制都是 Mesa 26.2.0-devel git-85fda3b364，都含 HOST_CACHED/COHERENT 字符串；差异是构建参数，不是 Mesa 版本。

## 实验表
| 实验 | 结果 | 结论 |
|---|---|---|
| profile 对比 | 同 pin/同 patch/同 extra_sources，仅 build_script_sha 不同 | 版本差异排除 |
| 二进制 strings | 两者都含 HOST_CACHED/COHERENT | 代码路径存在 |

## 下一步
- 用冻结 `ac02db9c` + 当前插件构建 hybrid（已出镜像 `2e50f267…`），上机看 device 是否建立。
