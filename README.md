# My-SurvivorDemo

使用 C++17、SFML 3、EnTT ECS 和 Windows Winsock UDP 实现的类吸血鬼幸存者游戏原型。主机负责世界模拟，也控制一名玩家；客户端发送输入并显示主机快照。当前会话支持一名主机玩家和一名客户端玩家。

## 当前功能

- 敌人刷新、追踪、圆形碰撞、击杀经验与升级选择。
- WASD 移动、鼠标瞄准、左键射击、Q 切换手枪/霰弹枪。
- 三种子弹碰撞筛选模式：全量遍历、原 3×3 网格、按碰撞半径查询的网格。
- 敌人和子弹对象池：预热、完整状态重置、休眠隔离、重复回收保护、闲置容量上限，以及每次激活的新网络 ID。
- 游戏标题栏实时 FPS 和池统计；可复现的碰撞/绘制基准及生命周期性能对照。

网络目前是基础原型。握手确认、重试、乱序处理、快照分包、预测校正和插值尚未实现；首次快照和多人重开存在已知生命周期问题。详见 [网络评估与修改清单](docs/network-review.md)。

## 构建

当前目标平台是 Windows。需要 CMake 3.16+、支持 C++17 的编译器，以及 SFML 3（Graphics/Window/System/Audio）、EnTT、nlohmann-json。项目通过 CMake 的包发现机制使用这些依赖，仓库不包含依赖库或编译产物。

本机已验证的组合为 GCC 10.3.0、SFML 3.0.2、EnTT 3.16.0、vcpkg `x64-mingw-dynamic` 和 Ninja。以下在项目根目录使用 PowerShell；将依赖和工具路径替换成自己的安装位置。

```powershell
$vcpkgRoot = 'D:/vcpkg'
$compilerBin = 'C:/TDM-GCC-64/bin'
$env:PATH = "$compilerBin;" + $env:PATH

# 依赖需已安装到与编译器匹配的 vcpkg triplet。
# Ninja 需在 PATH 中；也可设置 -DCMAKE_MAKE_PROGRAM=<ninja.exe 的绝对路径>。
cmake -S . -B build/release -G Ninja "-DCMAKE_CXX_COMPILER=$compilerBin/g++.exe" "-DCMAKE_TOOLCHAIN_FILE=$vcpkgRoot/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-mingw-dynamic -DCMAKE_BUILD_TYPE=Release
cmake --build build/release -j 3
```

输出文件位于 `build/release/bin/`。构建后会复制 assets；vcpkg 的动态依赖部署应复制 SFML 等 DLL，MinGW 运行时 DLL 还需要在程序目录或 PATH 中。若使用其他编译器，应采用匹配的依赖 triplet，并使用新的构建目录。

所有程序均从项目根目录运行，资源使用 `assets/...` 相对路径。不要直接双击无参数的游戏程序；需指定 `host` 或 `client`。精确的本机 Ninja 路径及构建证据见 [实施报告](docs/assessment.md)。

## 双端游玩

先在一个 PowerShell 窗口启动主机：

```powershell
.\build\release\bin\SurvivorDemo.exe host
```

再在另一个 PowerShell 窗口启动本机客户端：

```powershell
.\build\release\bin\SurvivorDemo.exe client 127.0.0.1
```

两台电脑测试时将 `127.0.0.1` 换成主机局域网 IPv4 地址，并允许主机接收 UDP 8888。只有获得焦点的窗口响应本机键鼠；同一台电脑上需切换窗口控制两名玩家。升级选择用鼠标点击，游戏结束时 R 重开，但联机重开仍有已知缺陷。

客户端可能因首快照启动竞态访问失效实体。当前双端启动命令用于尝试基础游玩，不能视为完整联机稳定性已通过验收。

## 观察数据与性能对照

主机标题栏每秒更新以下内容：

| 字段 | 含义 |
|---|---|
| `grid` / `legacy` / `naive` | 当前碰撞筛选模式 |
| `FPS` | 实际游戏窗口帧率 |
| `pool reused` | 敌人和子弹累计复用次数 |
| `idle E/B` | 闲置敌人数 / 闲置子弹数 |

主机承担敌人和子弹模拟，池统计应主要观察主机窗口。连续射击可观察复用次数增长，命中或到期回收可观察闲置数量变化。目前没有 RTT、丢包率或网络带宽的实时面板。

切换碰撞模式：

```powershell
.\build\release\bin\SurvivorDemo.exe host --collision=naive
.\build\release\bin\SurvivorDemo.exe host --collision=legacy
.\build\release\bin\SurvivorDemo.exe host
```

三种模式均启用对象池。不同局的随机刷怪会影响比较；定量验收应使用相同负载的基准，并避免与编译或其他重负载同时运行：

```powershell
.\build\release\bin\SurvivorBenchmark.exe --render --frames 60 --output docs/acceptance.csv
```

输出 `docs/acceptance.csv` 与 `docs/acceptance.csv.pool.csv`。前者记录候选/命中数量、碰撞与帧耗时均值/P95、基准 FPS；后者比较子弹创建销毁与池复用的耗时及新建实体数量。省略 `--render` 时只测碰撞逻辑，FPS 列表示逻辑吞吐。

**含绘制基准使用固定场景离屏渲染，不包含 AI、UDP、UI 或窗口呈现，因此不代表整局联网 FPS。** 本机记录见 [性能 CSV](docs/benchmark-render.csv)、[对象池 CSV](docs/benchmark-render.csv.pool.csv) 和 [评估报告](docs/assessment.md)。

## 测试与诊断

```powershell
ctest --test-dir build/release --output-on-failure
.\build\release\bin\SurvivorNetworkAudit.exe
```

CTest 覆盖对象池状态重置、休眠隔离、容量限制、延迟回收与重开、实际刷怪/武器、网络 ID，以及网格对全量几何碰撞的回归。测试使用真实纹理，因此执行环境需要能够创建 SFML 图形上下文。

UDP 诊断仅向本机 `127.0.0.1:28888` 发送测试报文，用于复现当前输入验证、收包积压和大快照缺陷。它不属于网络正确性通过测试；若无本机回包或端口冲突，结果不确定并返回非零退出码。

已验证 Release 构建、自动回归、含绘制基准和本机 UDP 诊断。完整双窗口游玩、联机重开、真实丢包/乱序和玩法视觉验收尚未完成。

## 项目结构

| 目录 | 内容 |
|---|---|
| `src/core` | 游戏循环、窗口、音频 |
| `src/components` | ECS 组件 |
| `src/systems` | 移动、AI、战斗、碰撞、生命周期、UI |
| `src/utils` | 网格、对象池、随机数、纹理缓存 |
| `src/net` | 游戏当前使用的 UDP 网络实现 |
| `tests` | 回归测试及 UDP 诊断 |
| `benchmarks` | 固定负载性能基准 |
| `docs` | 实测证据、[对象池说明](docs/object-pool.md)、[网络改造清单](docs/network-review.md) |
| `NetSandBox` | 未接入游戏的独立网络实验 |
