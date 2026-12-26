# 在 macOS 上通过 USB 配置 Wi-Fi

[English](wifi-setup.md)

这份指南适用于已刷入[支持加密存储的联网固件](README.md#remember-live-configuration-opt-in)、要换 Wi-Fi 的板子。准备一根 USB 数据线、新的 2.4 GHz WPA2 Wi-Fi 名称和密码，以及已导出 `ZENMUX_PLATFORM_KEY` 的终端环境。

## 1. 找到板子的串口

先拔掉板子的 USB 线，运行下面的命令。再插上板子，运行同一条命令。

```sh
find /dev -maxdepth 1 \( -name 'cu.usbmodem*' -o -name 'cu.usbserial*' \) -print | sort
```

插上后新增的路径就是板子的串口，例如 `/dev/cu.usbmodem2101`。重新插拔后编号可能变化。如果同时连了多块板，只拔插要配置的那一块。没有新增路径时，换一根支持数据传输的线，或把线直接插到 Mac 上试试。

## 2. 激活 Python 环境

打开一个终端，进入项目的 `firmware` 目录，激活 ESP-IDF v5.5.6 的 Python 虚拟环境。项目放在别处时，把下面的路径换成实际路径。

```sh
cd "$HOME/Documents/Workspace/ZenGadget/firmware"
source "$HOME/.espressif/tools/activate_idf_v5.5.6.sh"
python -c 'import serial'
```

激活脚本由 ESP-IDF 安装程序提供。如果当前终端已经在 ESP-IDF 环境里，并且能成功导入 `serial`，可以跳过 `source`。下面每个新开的终端都需要各自激活。

## 3. 先开串口转发，再进入配网模式

关掉已有的串口监视器。在第一个终端里，把示例路径换成第 1 步找到的串口，然后启动转发。

```sh
board_port=/dev/cu.usbmodem2101
mkdir -p build
python monitor_usb_live.py "$board_port" "build/usb-setup-$(date +%Y%m%d-%H%M%S).log"
```

保持这个终端运行。脚本会打印 `Provisioning relay:`，后面跟着类似 `/dev/ttys004` 的转发路径。直接打开物理串口可能让 1.75C 重启、回去尝试旧 Wi-Fi。先开转发，等这次重启结束后，再从屏幕进入配网模式。

等画面稳定后，长按任一页面顶部的状态文字，例如 `OFFLINE: RETRY`。如果用的是 1.3-C 棱镜板，在固件运行时按住 BOOT 至少 1.2 秒再松开。等板子重启并显示 `USB SETUP`。如果启动转发后屏幕已经显示 `USB SETUP`，直接进入下一步。

## 4. 保存新网络

打开第二个终端，重复第 2 步，并确认这个终端已导出 `ZENMUX_PLATFORM_KEY`。把下面的示例路径替换为第 3 步打印的转发路径。

如果是第一次使用加密保存，先完成[一次性存储初始化](README.md#remember-live-configuration-opt-in)，再执行 `--remember`。

```sh
python provision_usb_live.py --remember /dev/ttys004
```

按提示输入 Wi-Fi 名称和密码。即使是普通路由器，脚本也会显示 `Hotspot name (SSID)`。密码输入时隐藏，Key 由脚本从环境变量读取。

等终端显示 `Configuration saved in encrypted storage`。板子连上 Wi-Fi 并验证 ZenMux 额度后才会保存新配置。成功后可以在第一个终端按 Ctrl-C 关闭转发并拔掉 USB。下次通电时，板子会自动连接新网络。

## 配不上时

- **`No USB setup response`**。确认屏幕显示 `USB SETUP`，第一个终端的转发还在运行，第二个终端用的是打印出来的转发路径。如果重新打开过物理串口或重启过转发，再看一次屏幕，必要时重新长按进入配网模式。
- **`USB connection failed`**。检查数据线，重新比对插拔前后的设备列表。启动转发前，关闭其他占用物理串口的程序。
- **Wi-Fi 或 ZenMux 验证失败**。检查网络名、密码、2.4 GHz 频段和网络是否能上网。如果 ZenMux 返回 401 或 403，检查配网终端里的 Platform Key。验证失败会保留上次成功保存的配置。重试前先回到 `USB SETUP`。
- **`Encrypted storage is unavailable`**。确认刷的是支持加密存储的联网固件，并已初始化存储。新板参见[一次性存储初始化](README.md#remember-live-configuration-opt-in)。已初始化的板子换网时直接用 `--remember`。
