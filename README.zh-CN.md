# Vaibo 中文说明

Vaibo 是一个 Windows 64 位 GUI 小工具：启动后立即访问指定网址，之后按随机间隔（默认 1~300 秒）重复访问。设置保存在可执行文件同目录的 `Vaibo.ini`。

[English documentation](README.md)

## 功能

- 原生 Win32 GUI，单文件可执行程序，无需额外运行时
- 随机访问间隔，上下限可配置（1~86400 秒）
- 可设置开机自启，并选择开机自启时最小化到托盘
- 托盘图标右键菜单：显示 / 开始 / 停止 / 关于 / 退出
- 关闭或最小化时可隐藏到托盘
- 简体中文 / English 界面；默认跟随系统语言（任何中文区域显示中文，其余显示英文）
- 请求头携带 Chrome 风格的 `User-Agent`、`Accept`、`Accept-Language`
- 自签名 Authenticode 签名（`CN=Grandisoft`）
- 可选择启动时自动开始访问

## 文件

| 文件 | 说明 |
| --- | --- |
| `Vaibo.exe` | 已编译的 Win64 程序 |
| `Vaibo.cpp` | 程序源码 |
| `Vaibo.rc`、`resource.h`、`Vaibo.ico` | 资源：图标、关于对话框、版本信息 |
| `build.bat` | 重新编译脚本（MinGW-w64 x86_64） |
| `sign.ps1`、`sign.bat` | 自签名脚本（Windows SDK `signtool`） |
| `make_icon.py` | 生成多尺寸图标 |

## 编译

1. 安装 MinGW-w64（x86_64）与 Windows SDK 签名工具。
2. 如工具链路径不同，修改 `build.bat` 里的 `MINGWDIR`。
3. 运行 `build.bat` 生成 `Vaibo.exe`。
4. 运行 `sign.bat` 创建/使用自签名证书并签名。

自签名证书不在系统受信任根中，Windows 仍会提示“未知发布者”，属正常现象。如需消除提示，可自行将证书导入“受信任的根证书颁发机构”。

## 配置

可用界面“保存设置”，或直接编辑 `Vaibo.ini`：

```ini
[Settings]
Url=https://example.com
MinDelay=1
MaxDelay=300
AutoVisit=0
MinimizeToTray=0
RunAtBoot=0
StartMinAtBoot=0
```

`Language` 可省略：省略时跟随系统语言；设为 `0` 表示中文，`1` 表示 English。

## 克隆

```bat
git clone https://gitlab.com/wknet1988/vaibo.git
```

## 版权

© 2026 Grandisoft
