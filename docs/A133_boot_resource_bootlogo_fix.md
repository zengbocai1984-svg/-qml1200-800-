# A133 开机图片半屏黑屏修复记录

记录日期：2026-06-04

适用设备：HelperA333 / Allwinner A133，标清版本设备 `10.163.158.120`

## 现象

设备开机显示启动图片时，屏幕上半截黑屏、下半截显示正常。进入 Qt 程序后显示恢复正常。

这个现象说明屏幕硬件和 Qt 程序显示链路基本正常，问题更可能发生在系统早期启动图资源或 framebuffer 启动图写入阶段。

## 本次根因

本次最终确认不是 `/root/run_pulmonary.sh` 写 `/dev/fb0` 的问题，而是 `boot-resource` 分区本身有问题：

1. `/dev/mmcblk0p1` 实际分区大小是 `32MB`，但 FAT16 boot sector 里声明为 `262144` sectors，也就是 `128MB`。
2. 这个错误会导致读取启动图时发生越界读，内核日志出现：

```text
attempt to access beyond end of device
mmcblk0p1 ... limit=65536
```

3. `bootlogo-go.bmp` 原来是 `800 x 1280 x 32`，方向错误；早期启动阶段如果读取这个文件，会造成显示异常。

## 正确检查步骤

先检查 framebuffer，仅用于判断显示参数：

```sh
fbset -i
```

本设备正常输出关键参数：

```text
geometry 1280 800 1280 1600 32
LineLength 5120
Size 8192000
```

再检查 `boot-resource` 分区：

```sh
mkdir -p /tmp/boot-resource
mount -o ro /dev/mmcblk0p1 /tmp/boot-resource
file -s /dev/mmcblk0p1
file /tmp/boot-resource/BOOTLOGO.BMP /tmp/boot-resource/bootlogo-go.bmp
md5sum /tmp/boot-resource/BOOTLOGO.BMP /tmp/boot-resource/bootlogo-go.bmp
```

正确结果应满足：

```text
/dev/mmcblk0p1: ... sectors 65536 ... FAT (16 bit)
BOOTLOGO.BMP:    1280 x 800 x 32
bootlogo-go.bmp: 1280 x 800 x 32
```

并且两个启动大图最好相同，MD5 一致。

## 错误做法

不要只修改 `/root/run_pulmonary.sh` 并认为已经解决。这个脚本只影响 Linux 用户态启动 Qt 程序前的 framebuffer 写图；如果黑屏发生在更早的 U-Boot/kernel boot-resource 阶段，必须修 `/dev/mmcblk0p1`。

不要继续往已经损坏或容量声明错误的 FAT 分区里追加备份目录。之前分区声明为 128MB，但真实只有 32MB，继续追加文件会让文件链更容易越界。

## 修复方法

本次采用的稳定修复方法是重建一个干净的 32MB FAT16 `boot-resource` 镜像，再整块写回 `/dev/mmcblk0p1`。

本地脚本：

```text
D:\QTproject\ubuntu\Pulmonary_1200x800\tools\build_boot_resource_fat16.py
```

本地重建材料：

```text
D:\QTproject\ubuntu\Pulmonary_1200x800\boot_resource_rebuild\
```

关键要求：

1. FAT16 boot sector 的 total sectors 必须是 `65536`。
2. `bootlogo.bmp` 和 `bootlogo-go.bmp` 都必须是 `1280 x 800 x 32`。
3. 本次将 `bootlogo-go.bmp` 直接设为与 `bootlogo.bmp` 相同，避免方向错误。
4. 不把历史 `backup_*` 目录放回 boot-resource 分区。

## 写回前备份

写回前必须备份原始分区：

```sh
sync
umount /tmp/boot-resource 2>/dev/null || true
dd if=/dev/mmcblk0p1 of=/data/boot-resource-p1-backup-20260604.img bs=1M count=32
sha256sum /data/boot-resource-p1-backup-20260604.img
```

本次远端备份文件：

```text
/data/boot-resource-p1-backup-20260604.img
```

## 写回命令

上传镜像到设备后写回：

```sh
sync
umount /tmp/boot-resource 2>/dev/null || true
dd if=/tmp/boot-resource-32m.img of=/dev/mmcblk0p1 bs=1M conv=fsync
sync
```

写回后重新挂载验证：

```sh
mount -o ro /dev/mmcblk0p1 /tmp/boot-resource
file -s /dev/mmcblk0p1
file /tmp/boot-resource/BOOTLOGO.BMP /tmp/boot-resource/bootlogo-go.bmp
md5sum /tmp/boot-resource/BOOTLOGO.BMP /tmp/boot-resource/bootlogo-go.bmp
```

## 本次最终验证结果

```text
/dev/mmcblk0p1: ... sectors 65536 ... FAT (16 bit)
/tmp/boot-resource/BOOTLOGO.BMP:    1280 x 800 x 32
/tmp/boot-resource/bootlogo-go.bmp: 1280 x 800 x 32
c00d0cf52a2ce7db8e536f736505d76d  /tmp/boot-resource/BOOTLOGO.BMP
c00d0cf52a2ce7db8e536f736505d76d  /tmp/boot-resource/bootlogo-go.bmp
```

设备断电重启后，用户确认开机图片半屏黑屏问题已修复。
