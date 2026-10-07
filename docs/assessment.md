# 三项需求评估与实施结果

日期：2026-10-07。项目实际基线：C++17 / SFML 3.0.2 / EnTT 3.16.0 / Windows Winsock，GCC 10.3.0。

## 工时判断与本次范围

| 需求 | 预计工作量 | 本次交付 |
|---|---|---|
| 优化量化 | 1–1.5 小时 | 已新增可复现基准、保留全量/原网格/新网格三种模式、输出碰撞耗时与包含绘制的基准 FPS，实际运行游戏显示 FPS。 |
| 网络评估 | 评估约 0.5–1 小时；基础可靠性实施约 6–10 小时 | 已完成代码审查与本机 UDP 诊断；可靠 UDP 重构超过两小时，交付待修改清单供审查。 |
| 敌人/子弹对象池 | 1–2 小时 | 已接入实际系统，完成预热、状态重置、回收、休眠隔离、闲置上限、网络身份更新与回归测试。 |

这些是开发与验证的工程估算，不是逐项工时日志。网络评估范围和缺陷见 [network-review.md](network-review.md)，对象池机制见 [object-pool.md](object-pool.md)。

## 性能实测

**下面的 FPS 是“真实碰撞系统 + 固定场景离屏绘制”的基准吞吐，不代表正常整局游戏、联网游戏或显示器实际呈现帧率。** 它包含相同纹理、背景、1280×720 视口、全部活跃 Sprite 绘制、RenderTexture display 和 `glFinish`，没有把碰撞函数耗时的倒数包装成整局 FPS。基准不包含 AI、输入、刷怪、音频播放、UDP、UI、动态生命周期，也不包含窗口交换缓冲；正常游戏瓶颈与收益会不同。

环境：本机 RTX 4060 Laptop GPU；Release `-O3 -DNDEBUG`。随机种子 20261007，世界 4000×4000，网格边长 200。每种场景/算法预热 10 帧，采样 60 帧，重复 3 轮，轮换算法顺序；各算法用同一 registry、坐标、半径和纹理，子弹伤害为 0，位置固定，避免对象数量变化干扰。

全量遍历是本次新增的参考对照，没有历史版本的完整帧日志；原 3×3 查询从项目原逻辑保留为 `legacy_grid`。新方法以敌人最大半径 + 当前子弹半径确定查询范围，使用二维整数坐标键，避免世界外坐标形成同一桶别名，并支持跨多个格子的较大碰撞半径。没有把桶分配时间排除在碰撞耗时之外。

| 场景（敌人 / 子弹） | 全量遍历 FPS | 原 3×3 网格 FPS | 新半径网格 FPS | 原网格相对全量提升 | 新网格相对原网格提升 |
|---|---:|---:|---:|---:|---:|
| 集中在 300×300 区域，4000 / 800 | 15.9 | 20.4 | 47.2 | +28.6% | +130.7% |
| 均匀分布，1000 / 200 | 273.9 | 2408.4 | 2753.5 | +779.3% | +14.3% |
| 均匀分布，4000 / 800 | 16.8 | 444.6 | 707.8 | +2549.8% | +59.2% |

例：4000 敌人 / 800 子弹均匀分布，候选对数从 **3,200,000 → 67,993 → 13,618**；每帧实际命中均为 **650**。三个算法在三种基准场景的命中计数完全一致。聚集场景的旧网格仍遍历 3,200,000 对，新网格遍历 1,205,900 对，说明收益依赖空间分布。

平均碰撞耗时（同一含绘制基准中分段测量）：

| 场景 | 全量遍历 ms | 原网格 ms | 新网格 ms |
|---|---:|---:|---:|
| 均匀，1000 / 200 | 3.2690 | 0.1511 | 0.1027 |
| 均匀，4000 / 800 | 58.4821 | 1.2763 | 0.5166 |
| 聚集，4000 / 800 | 61.7503 | 47.7234 | 20.0764 |

完整均值、P95、候选数、命中数和每秒基准帧数见 [benchmark-render.csv](benchmark-render.csv)，执行参数与 GPU 见 [benchmark-render.log](benchmark-render.log)。FPS 定义为 1000 / 平均帧耗时(ms)，百分比为 `(新 FPS / 旧 FPS - 1)×100%`。

新网格平均复杂度是建桶 O(E) 加局部查询及候选遍历；半径较小时接近 O(E+B+K)，K 为候选对数。大量敌人堆在同一局部范围时仍可能退化到 O(BE)，不能保证所有负载都有同样提升。玩家对敌人的碰撞仍采用原来的全量遍历。

## 对象池实测

51,200 次子弹获取/回收，256 个同时活跃对象，预热后测量，交替顺序重复五轮：

- 原 create/destroy：中位耗时 **7.7852 ms**。
- 预热对象池：中位耗时 **4.8277 ms**，耗时下降约 **38.0%**。
- 测量阶段创建实体数：**51,200 → 0**；池预热阶段已创建 256 个实体，预热时间未计入。

这是创建/回收路径的收益，不能直接声称整局 FPS 提升 38%。EnTT 原本也会复用存储；详细数据见 [benchmark-render.csv.pool.csv](benchmark-render.csv.pool.csv)。

## 构建与复现

原 `build/` 使用的 `mingw32-make.exe` 在本机报系统 DLL 重定位错误。本次使用现有 Ninja 创建独立 `build/release/`，没有安装编译器或更换第三方库，也没有覆盖原 Debug 配置。

从项目根目录使用 PowerShell：

```powershell
$env:PATH = 'C:/TDM-GCC-64/bin;' + $env:PATH
cmake -S . -B build/release -G Ninja '-DCMAKE_MAKE_PROGRAM=D:/vcpkg/downloads/tools/ninja-1.13.2-windows/ninja.exe' '-DCMAKE_CXX_COMPILER=C:/TDM-GCC-64/bin/g++.exe' '-DCMAKE_TOOLCHAIN_FILE=D:/vcpkg/scripts/buildsystems/vcpkg.cmake' -DVCPKG_TARGET_TRIPLET=x64-mingw-dynamic -DCMAKE_BUILD_TYPE=Release
cmake --build build/release -j 3
ctest --test-dir build/release --output-on-failure
./build/release/bin/SurvivorBenchmark.exe --render --frames 60 --output docs/benchmark-render.csv
```

只测碰撞可省略 `--render`；此时 CSV 的 `pipeline=collision_only`，`measured_fps` 只是逻辑处理吞吐。不要和包含绘制的 FPS 混用。运行基准期间避免编译、其他重负载、垂直同步/限帧差异和电源模式变化。

正常运行新版本：

```powershell
./build/release/bin/SurvivorDemo.exe host --collision=naive
./build/release/bin/SurvivorDemo.exe host --collision=legacy
./build/release/bin/SurvivorDemo.exe host
```

最后一条使用新网格，三种模式都启用对象池，窗口标题每秒显示实际游戏 FPS 与池复用计数。普通刷怪位置含随机数，因此手动不同局的 FPS 只能作观察；上面的固定负载基准才是可复现对照。

本机网络诊断：

```powershell
./build/release/bin/SurvivorNetworkAudit.exe
```

诊断使用回环端口 28888，需要允许本机 UDP 通信；不能在受限执行环境无回包时把输出当成协议结论。它用于复现现有缺陷，不是网络正确性通过测试。

## 验证范围

- 最终 Release 游戏、测试与基准可执行文件构建成功。
- CTest 1/1 通过，包含对象池/生命周期/武器/ID/网格的五组检查，见 [test-results.log](test-results.log)。
- 含绘制基准完成并正常退出；三种算法命中数一致。
- 已复现本机 UDP 输入来源/字段校验缺失、收包积压、大快照收发错误，见 [network-audit.log](network-audit.log)。
- **没有完成双窗口联网游玩、联机重开、真实丢包/乱序测试或玩法视觉验收。** 现有首快照、本地玩家生命周期、远程玩家重开、HP/升级状态同步问题仍待网络阶段解决。
- 没有新增可靠协议、ACK 重传、插值或预测校正；网络改造按超过两小时的范围留给审查。原 `.vscode/tasks.json` 未修改。