# 对象池实现说明

范围：主机/本地模拟的敌人和子弹。玩家没有高频创建/销毁，不放入池；客户端的远程显示实体仍由快照维护，其复用要和后续完整快照/会话生命周期一起设计。

## 运行机制

`src/utils/EntityPool.hpp` 由 `Game` 持有并引用同一个 EnTT registry。敌人和子弹使用两个空闲列表，保留 entity、Transform、Velocity、Collision、Renderable/Sprite 与各自玩法组件。

- 获取：优先取空闲实体，移除 Dormant 标记；空池时创建实体和组件。每次重新初始化位置/上一帧位置、速度、血量、伤害、寿命、目标玩家以及 Sprite 的颜色、旋转、缩放和原点。
- 回收：移除 NetworkId，加 Dormant，放回对应列表。重复回收同一对象不会重复入池；闲置容量已满则销毁，避免空闲列表无限增长。
- 休眠对象：移动、敌人 AI、碰撞、寿命、绘制、快照视图都排除 Dormant；玩家视图不用排除，因为玩家不入池。未来新增敌人/子弹系统时也应遵守这一筛选规则。
- 延迟回收：保留 LifeTimeSystem 的统一回收点，碰撞命中后不立即改变遍历中的组件存储；同一子弹被“碰撞 + 到期”同时请求回收也只入池一次。
- 身份：内部实体句柄可以复用，但每次激活分配新的 NetworkId；敌人/子弹共用一个单调 ID 序列，替代原本从 10000/20000 开始但最终可能重叠的两个序列。休眠对象不发送到网络。
- 重开：先清延迟回收队列和池空闲句柄，再清 registry，重置刷怪计时并重新预热。网络 ID 序列不回退。网络会话/远程玩家的重开缺陷仍列在网络清单中。

默认进入主机模式预热 **128 个敌人、256 个子弹**；闲置上限分别是 **512、1024**。这是空闲保留上限，活跃对象仍可增长；EnTT 的组件存储可能保留历史峰值容量，不代表立刻向操作系统归还内存。

EnTT 本身已经复用实体槽位和组件数组容量。本次池进一步保留实体与组件对象，减少反复构造/删除组件和 Sprite；不是每次原来的 `registry.create()` 都对应一次系统级堆分配。Sprite 重置仍有成本，因此性能收益以实测为准。

## 接入点

- `EnemySpawnSystem` → `pool.acquireEnemy()`。
- `CombatSystem` → `pool.acquireProjectile()`，手枪 1 发，霰弹枪 3 发。
- `LifeTimeSystem` → `pool.release()`；非池对象仍使用 `registry.destroy()`。
- `CollisionSystem` / `SpatialGrid` / `MovementSystem` / `EnemyAISystem` / `Game::render` / 快照枚举 → 排除 Dormant。

保留了现有碰撞行为：一枚子弹同一更新中可以命中多个重叠敌人。本次没有额外改成单次命中。

## 自动验证

`tests/SimulationTests.cpp` 使用实际系统和纹理，失败抛异常，Release 模式下不会因为 NDEBUG 而关闭断言检查。CTest 的 `simulation_regressions` 包含五组检查：

1. 敌人/子弹句柄复用、全部关键状态重置、不同种类隔离、休眠对象不移动、不进入快照、网络 ID 不复用。
2. 预热数量、闲置上限、超额销毁、清 registry 后无旧回收请求/空闲句柄。
3. 碰撞死亡、击杀/经验、碰撞与到期重复请求、到期回收、非池对象销毁。
4. 实际刷怪、手枪/霰弹枪数量、ID 唯一性，以及 50 批复用达到稳定创建数量。
5. 网格与全量几何碰撞结果比较：801 个实体、302 次查询，含负坐标、世界外坐标、较大碰撞半径、边界相切与休眠实体。

另外 `SurvivorBenchmark` 会比较 51,200 次真实子弹生命周期的 create/destroy 与预热池获取/回收耗时，交替测试顺序，重复五轮；验证预热后新建数量为 0。

## 使用

从项目根目录运行新编译版本：

```powershell
./build/release/bin/SurvivorDemo.exe host
./build/release/bin/SurvivorDemo.exe host --collision=naive
./build/release/bin/SurvivorDemo.exe host --collision=legacy
```

默认使用按半径查询的网格。窗口标题每秒显示实际运行 FPS、累计池复用次数、闲置敌人/子弹数量；这可以在正常玩法中观察池是否命中。客户端命令仍为 `client 127.0.0.1`，但现有网络启动竞态尚未修复，不能把本次对象池测试视为联机完整验收。

旧的 `build/bin/SurvivorDemo.exe` 不是本次新版本；本次构建输出在 `build/release/bin/`。
