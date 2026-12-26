# B 当前工作成果

本目录保存 B 当前的 FocusLink 手环端成果，**尚未与远程 `main` 上 A/C 的最新接口完全合并**。具体差异、合并前需要处理的问题和当前遗留见 [STATUS.md](STATUS.md)。

## 目录内容

- [FocusLink/](FocusLink/)：B 的手环端工程与本次本地联调用的 C 模块。
  - [FocusLink/README.md](FocusLink/README.md)：工程说明、硬件方案、编译记录和已知问题。
  - [FocusLink/docs/ui-preview.png](FocusLink/docs/ui-preview.png)：圆屏 UI 预览。
  - [FocusLink/dist/](FocusLink/dist/)：当前编译产物。
  - [FocusLink/web/](FocusLink/web/)：电脑端页面与生成脚本。
- [STATUS.md](STATUS.md)：与远程 `main` 的接口/接线差异、未完成项和合并注意事项。

## 当前状态

- 已包含 B 的圆屏 UI 美化、帧缓冲内部 RAM 修复、文字颜色修复、触摸坐标软件手势。
- 触摸软件手势与屏幕刷新的最终共存仍需要上板复核；在本快照保存时尚未完成最终联调。
- 远程 `main` 上 A/C 的新代码没有在本目录中覆盖；合入主线时请单独处理接口适配。
- 本目录包含本地联调用 C 版本，不代表远程 C 的最新实现。

## 相关链接

- 仓库主分支：[jiboren/FocusBand](https://github.com/jiboren/FocusBand)
- 本次合并 PR：[#6](https://github.com/jiboren/FocusBand/pull/6)
- B 的分支：[b-work](https://github.com/jiboren/FocusBand/tree/b-work)
