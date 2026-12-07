# xaga-ko — 为小米 xaga（Redmi Note 11T Pro / POCO X4 GT）的**原厂内核**编译树外模块

这个仓库只做一件事：拿一份**已经编译好的内核树缓存**（headers + `Module.symvers`），编译出能在原厂 ROM 上直接加载的 `.ko`。

不重新编内核、不刷 boot、不动 vendor 分区。

## 为什么需要"缓存"

树外模块要能被内核接受，需要两样东西：

| 需求 | 来源 |
|---|---|
| 内核头文件、生成的 `include/generated/*` | 内核源码树 |
| **`Module.symvers`**（每个导出符号的 CRC） | **只有完整编译过一次内核才会产生** |

`Module.symvers` 是硬门槛：`CONFIG_MODVERSIONS=y` 的内核在加载模块时逐符号比对 CRC，模块里没有对应 CRC 或数值不符就拒载。所以本仓库第一次会下载一份打包好的内核树（约 300–500 MB），之后每次都复用，编译本身只要 1–2 分钟。

## 目录

```
config/stock_5.10.226.config.gz   设备上 /proc/config.gz 的原样备份，作为参照
ko/ntsync/ntsync.c                NT 同步原语驱动（WildKernels 从上游 backport 到 5.10 的同一份源码）
ko/ntsync/Makefile                obj-m 定义
ko/include/uapi/linux/ntsync.h    驱动需要的 uapi 头
.github/workflows/build-ko.yml    编译流水线
```

## 目标内核

| 项 | 值 |
|---|---|
| 机型 | xaga（22041216C，MT6895） |
| UTS_RELEASE | `5.10.226-android12-9-00047-g4968e29b7f92-ab12786767` |
| KMI | `android12-5.10` 代次 9 |
| 内核基线 | GKI `common-android12-5.10-2024-11`（sublevel 226） |
| 页大小 | 4K |
| 加载方式 | `ksud insmod`（KernelSU LKM 模式） |

## 编译

Actions → **Build kernel modules** → Run workflow。

产物：`ntsync-ko` artifact，里面是 `ntsync.ko`。

## 在设备上加载

```sh
# 临时加载，重启失效
ksud insmod /data/adb/modules/xaga-ko/ntsync.ko

# 确认
ls -l /dev/ntsync
```

要开机自动加载，把 `.ko` 放进任意 KernelSU 模块的目录，在 `post-fs-data.sh` 里调用 `ksud insmod`。

卸载：

```sh
rmmod ntsync
```

## 加载失败的排查

| 报错 | 含义 | 处理 |
|---|---|---|
| `invalid module format` | vermagic 不符 | 检查 `LOCALVERSION` 是否为目标内核的 UTS_RELEASE 后缀 |
| `disagrees about version of symbol X` | CRC 不符 | 缓存树与目标内核基线不一致，重新生成缓存 |
| `Unknown symbol X` | 符号未导出（`CONFIG_TRIM_UNUSED_KSYMS` 裁掉了） | 该功能无法以模块实现，只能改内核 |

## 许可

`ko/ntsync/ntsync.c` 来自 Linux 内核（GPL-2.0），其余为本仓库脚本。
