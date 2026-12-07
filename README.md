# xaga-ko — 为小米 xaga（Redmi Note 11T Pro / POCO X4 GT）的**原厂内核**编译树外模块

这个仓库只做一件事：拿一份**已经编译好的内核树缓存**（headers + `Module.symvers`），编译出能在原厂 ROM 上直接加载的 `.ko`。

不重新编内核、不刷 boot、不动 vendor 分区。

## 为什么不需要编译整个内核

加载 `.ko` 只需要内核**接受**它。两个门槛：

| 门槛 | 是否需要满足 | 依据 |
|---|---|---|
| vermagic 字符串一致 | **不需要** | 你机器上已经能用的 `susfs_guard_lkm-android12-5.10.ko` 和 `droid_lkm.ko`，vermagic 都是 `5.10.252-dirty`，而设备是 `5.10.226-android12-9-...`，差了一整个 sublevel 照样加载 |
| 符号 CRC（`Module.symvers`）一致 | **不需要** | 同上，那两个模块是在没有本机 symvers 的情况下编的 |

原因是 `ksud insmod` 加载模块时带了 `MODULE_INIT_IGNORE_VERMAGIC | MODULE_INIT_IGNORE_MODVERSIONS`——跳过这两项检查。

所以本仓库只需要**内核头文件**（编译用），第一次同步一次 GKI 源码并缓存，之后每次构建 3–6 分钟。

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

## 实测结论（2026-12-08）

流水线本身工作正常：headers 缓存 + 编译一轮约 4 分钟，产出可加载的 `.ko`。

**但 ntsync 在这台机器上用不了**，实测记录：

| 观察 | 结果 |
|---|---|
| `ksud insmod ntsync.ko` | 返回成功，`/proc/modules` 可见，`/sys/module/ntsync/initstate=live` |
| `/dev/ntsync` | **始终不出现** |
| `/sys/class/misc/ntsync` | **不存在**（`/proc/misc` 条目数不变） |
| 对照：极简 probe 模块（只 `misc_register` + `pr_info`） | 同样加载成功、同样**没有**设备、`dmesg` 里也没有它的 `pr_info` |
| `rmmod ntsync` | **内核 panic → 手机重启** |

结论：模块被加载了，但**它的 `init` 没有被正确执行**。用 `gki_defconfig` 和用设备原版 `config.gz` 编出来的结果一样，说明不是单一 config 选项的问题，而是内核版本差异（GKI 5.10.276 头文件 vs 设备 5.10.226 + 小米补丁）导致 `struct module` 等核心结构的解释不一致。

`rmmod` 会 panic，是因为卸载路径按错误的字段偏移去操作 `__this_module`。

### 因此

- **不要 `rmmod` 这些模块**，要卸载就重启（重启后不会自动加载）。
- ntsync 想要真正可用，只能**编进内核**（AK3 路线），树外模块在当前条件下不可靠。
- 本仓库的基础设施（缓存 headers、4 分钟构建、任意 `ko/<name>/`）可以继续用于别的模块，但每个新模块都要先做「init 是否真的执行」的验证，别假设加载成功就等于工作正常。
