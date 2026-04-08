# CLion + Keil 工作流

这个仓库现在支持一套分工明确的流程：

- `CLion`：编辑、跳转、补全、检查、快速语法构建
- `Keil uVision`：正式编译、下载、板级调试

## 已添加的配置

- `CMakeLists.txt`：同步 `MDK-ARM/Sentry_plus.uvprojx` 里的源码、头文件路径和宏定义
- `cmake/arm-none-eabi-toolchain.cmake`：让 `CLion` 使用 `arm-none-eabi-gcc`
- `CMakePresets.json`：提供 `arm-debug` 和 `arm-release` 预设
- `tools/keil.ps1`：自动查找 `UV4.exe`，并支持打开、构建、重建 `Keil` 工程

## 当前机器识别到的工具链路径

- CLion 自带 CMake：`C:\Program Files\JetBrains\CLion 2025.3.3\bin\cmake\win\x64\bin\cmake.exe`
- CLion 自带 Ninja：`C:\Program Files\JetBrains\CLion 2025.3.3\bin\ninja\win\x64\ninja.exe`
- ARM GNU Toolchain：`C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.3 rel1\bin\arm-none-eabi-gcc.exe`
- Keil uVision：`C:\Users\ZipperWang\AppData\Local\Keil_v5\UV4\UV4.exe`

## CLion 里怎么配

1. 用 `CLion` 打开项目根目录。
2. 进入 `Settings | Build, Execution, Deployment | Toolchains`。
3. 新建或修改一个本地 Toolchain，填入这些路径：
   - `CMake`：`C:\Program Files\JetBrains\CLion 2025.3.3\bin\cmake\win\x64\bin\cmake.exe`
   - `Build Tool`：`C:\Program Files\JetBrains\CLion 2025.3.3\bin\ninja\win\x64\ninja.exe`
   - `C Compiler`：`C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.3 rel1\bin\arm-none-eabi-gcc.exe`
   - `C++ Compiler`：`C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.3 rel1\bin\arm-none-eabi-g++.exe`
   - `Debugger`：`C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.3 rel1\bin\arm-none-eabi-gdb.exe`
4. 进入 `Settings | Build, Execution, Deployment | CMake`。
5. 直接选 `arm-debug` 预设，或者手动填写：
   - `Generator`：`Ninja`
   - `Build directory`：`cmake-build-arm-debug`
   - `Toolchain file`：`cmake/arm-none-eabi-toolchain.cmake`
6. 重新加载 CMake。

## 日常使用方式

- 平时在 `CLion` 里写代码。
- 需要做快速交叉编译检查时，用 `sentry_plus_firmware` 目标。
- 想在 `CLion` 里直接触发 `Keil`，可以用 `keil_open`、`keil_build`、`keil_rebuild` 这几个 CMake 目标。
- 真正下载到板子、连仿真器调试时，还是用 `MDK-ARM/Sentry_plus.uvprojx`。

## 重要说明

`MDK-ARM/startup_stm32f427xx.s` 使用的是 `Keil ARMASM` 语法，不是 GNU 汇编语法。所以这个 `CMake` 工程是给 `CLion` 提供嵌入式代码模型和交叉编译检查用的，不替代 `Keil` 的正式固件构建链路。

## 版本提醒

`CMakePresets.json` 里把当前机器的 `CLion 2025.3.3` 自带 `ninja.exe` 路径写死了。如果你后面升级了 `CLion`，记得同步修改这个路径。
