<p align="center"><a href="README.md">English</a> · <a href="README.ko.md">한국어</a> · <strong>简体中文</strong></p>

<p align="center">
  <a href="assets/logo.png"><img src="assets/logo.png" width="180" height="180" alt="剥开的橘子上印有 Peel 3DS 字样"></a>
</p>

<h1 align="center">Peel 3DS</h1>

<p align="center">
  <a href="https://github.com/ievy3/Peel-3DS/releases"><img src="assets/current-release.svg" alt="最新版本"></a>
  <a href="https://github.com/ievy3/Peel-3DS/releases"><img src="assets/github-downloads.svg" alt="GitHub 发布附件累计下载次数"></a>
</p>

<p align="center">一款独立运行的双屏 Nintendo 3DS 模拟器，针对 RG DS Plus 优化了模拟核心和图形驱动。</p>

<p align="center"><a href="https://github.com/ievy3/Peel-3DS/releases/tag/v0.1.0"><strong>v0.1.0 · 预发布版</strong></a> · 在 BananaOS 0.7.0 上手动安装</p>

<p align="center">
  <a href="https://github.com/ievy3/Peel-3DS/releases/download/v0.1.0/Peel-3DS-v0.1.0-BananaOS-aarch64.zip"><strong>下载 ZIP · AArch64 · 25.9 MiB</strong></a> · <a href="#安装到-bananaos-070">安装方法</a> · <a href="THIRD_PARTY.md">致谢与源码</a>
</p>

<p align="center">
  <a href="assets/screenshots/library-en.png"><img src="assets/screenshots/library-en.png" width="46%" alt="游戏库和触控面板"></a>
  <a href="assets/screenshots/quick-en.png"><img src="assets/screenshots/quick-en.png" width="46%" alt="内部分辨率为 1 倍的快速设置"></a>
</p>

<sub>在 QEMU 中运行原版 BananaOS 0.7.0 时截取的游戏库和快速设置画面。游戏库中显示的是随附的输入测试。</sub>

## Peel 有哪些不同？

- **双屏游戏库** — 在上屏浏览游戏，轻触下屏即可启动游戏或添加到收藏。
- **单独设置** — 为每款游戏分别设置内部分辨率、上屏显示模式和图像放大方式。
- **针对 RG DS Plus 优化** — Peel r20 核心和修改过的 Mesa 驱动在 Mali-G52 上复用着色器，减少 CPU 与 GPU 之间的数据复制。只有 Peel 会加载随附的驱动。
- **跳帧与插帧** — 游戏变慢时，自动跳过部分上屏画面有助于维持运行速度。也可开启 Zest Light 让上屏动作更流畅，游戏本身的速度保持不变。

[核心和驱动改动 · r1 至 r20 开发历程与实测结果](docs/r20.zh-CN.md)

## 安装到 BananaOS 0.7.0

**RG DS Plus** 已测试菜单操作和短时间游戏。**RG DS** 仍处于实验阶段，仅在软件环境下验证了 640×480 布局。

1. 下载 [v0.1.0 ZIP](https://github.com/ievy3/Peel-3DS/releases/download/v0.1.0/Peel-3DS-v0.1.0-BananaOS-aarch64.zip)。已安装 RC3 的用户无需重复安装，两个版本的内容相同。
2. 关闭掌机并取出第一张 SD 卡。若已有 `peel/` 和 `3ds-dev/` 目录，请先备份。
3. 将 ZIP 解压到**第一张卡的数据分区根目录**。合并已有的 `store/` 目录，保留其他应用。确认 `store/tiles/Peel 3DS.sh` 存在。
4. 将自己导出并解密的游戏或自制程序放入任意一张卡的 `roms/3ds/` 目录。安装包不含商业游戏或主机密钥。
5. 插回 SD 卡，打开 [**Apps → Peel 3DS**](assets/screenshots/bananaos-apps.png)，按 **A** 启动游戏。

**没有游戏也能测试。** 在空游戏库中选择 **Test controls** 即可测试按键和触屏。

<details>
<summary>校验安装包 · SHA-256</summary>

```text
67aed5d08e4b8726b73de32de7618e2a9dad2c15bf5ceb9636e08f3253967b5e
```

</details>

## 常用操作

| 位置 | 按键 | 功能 |
| --- | --- | --- |
| 游戏库 | **Select** | 搜索当前标签页 |
| 游戏库 | **X** → **Y** | 打开全局设置，再切换到当前游戏的设置 |
| 游戏中 | **F** | 打开暂停菜单 |
| 游戏中 | **F + L3** | 切换上屏显示模式 |
| 游戏中 | **F + Y** | 切换帧率显示 |
| 游戏中 | **F + Start** | 退出游戏并返回游戏库 |

占用内存较多的游戏长时间运行后可能退出。请经常存档，退出前也请先在游戏中保存进度。

[使用指南](docs/guide.zh-CN.md) · [图形与语言设置](docs/guide.zh-CN.md#全局设置和单独设置) · [存档、排查问题和卸载](docs/guide.zh-CN.md#存档排查问题和卸载)

## 致谢与许可

[Noctil Patchworks (@ievy3)](https://github.com/ievy3) 为 RG DS Plus 修改了 Azahar RF 核心和 Mesa 驱动，并开发了双屏前端与独立应用。

[构建与测试](test-device/README.md) · [致谢、许可和源码](THIRD_PARTY.md) · [补充许可声明](test-device/vendor/THIRD-PARTY-NOTICES.txt)
