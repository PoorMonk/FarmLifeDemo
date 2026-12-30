# FarmLifeDemo

当前使用 **Unreal Engine 5.9**。用 UE 5.9 打开 `FarmLifeDemo.uproject`，默认关卡为 `/Game/Farm/Maps/L_Farm`。从 5.5 升级时，用 5.9 重新生成 Visual Studio 工程，编译 `FarmLifeDemoEditor`（Development Editor / Win64）。

提交地图改动时，请一并提交 `Content/__ExternalActors__` 和 `Content/__ExternalObjects__` 中对应的场景数据。复制或备份项目时请保留整个 `Content` 目录，以免丢失农田、地形或玩家出生点等对象。

## 当前玩法与复测

- 从出生点往左前方走几步（`W+A`），四根矮木桩之间是 **4 × 4 样田**。面朝想操作的格子，留出约一步的距离。鼠标转镜头，按住 `Ctrl` 向上滚动拉近，向下滚动拉远。原来的四块对照田还在出生点右侧。
- 看脚前的四角框和热栏上方的提示。金色表示可以操作，蓝色表示今天已浇水，橙色表示需要换工具、靠近或换位置。A1 至 D4 是格子编号。
- 快捷栏共 **10 格**。按 `1` 至 `9` 选择对应格，按 `0` 选第 10 格，按 `[` 收起工具。开局前六格依次是宽刃锄头、水壶、萝卜种子、镰刀、斧头和镐子，后四格留空。后三把工具可以装备和手持移动，割草、砍树、采矿暂未开放。
- 滚轮向下选下一件，向上选上一件，跳过空槽并首尾循环。空手时向下从第一件开始，向上从最后一件开始。睡眠确认框打开时，滚轮暂停换槽和缩放。
- 按 `1` 选锄头、`E` 翻地，再按 `3` 选萝卜种子、`E` 播种。农夫俯身撒种，种子落地时从初始的 5 颗中扣除 1 颗。样田里也可以按住 `E` 沿一行慢走，连续翻地、播种或浇水。松手停止连作，短按启动的单次动作会完成。动作生效前换槽会取消该次操作。
- 按 `2` 选水壶、`E` 浇水，等提示变成“今日已浇水”后睡觉或按调试键 `]` 跨天。每天重新浇水，累计 3 个浇过水的夜晚后即可收获。
- 面朝成熟萝卜按 `E` 即可收获。农夫会暂时收起工具，迈步弯腰拔起萝卜，然后重新拿起工具。也可以先按 `[` 空手再收获。看到“收获  +1”时，萝卜已放进背包。背包满时会保留成熟作物，收获成功后可原位重新翻地。
- 在床边按 `E` 打开睡眠确认框。按 `N` 取消，日期不变。按 `Y` 确认，日期推进一天。两种操作都会关闭弹窗并恢复交互。

目前进度只保留在本次游戏会话。新开 `-game` 会话后在控制台运行 `Automation RunTests FarmLifeDemo.Inventory` 复测数字键、滚轮换槽和缩放。`Automation RunTests FarmLifeDemo.Field.WorkAndHarvest` 复测开局装备、农田和满包收获，会改变地块、日期、玩家位置和库存。`Automation RunTests FarmLifeDemo.UI.SleepPrompt` 复测睡眠，会推进一天。运行后重开游戏即可恢复初始状态。

用 Live Coding 改动农作组件后，在同一编辑器窗口重新开始游戏，选锄头并朝显示金色“E 翻地”的空格短按一次 `E`。落锄后应只出现一块耕地，提示切换为播种。这个检查能发现只在热更新后出现的角色组件引用错误。

版本计划、实测结果和模型源文件见 [开发计划](DEVELOPMENT_PLAN.md#第一块样田)。

以下按日期保留开发记录，旧版按键和待办以本节为准。

## 2026.5.27 - 2026.5.28
- 创建 UE 5.5 C++ 第三人称项目。
- 搭建一个极小灰盒农场场景。
- 放置玩家、农田地块、床、出售箱占位物。
- 实现最小可用的交互系统。
- 玩家可以靠近对象，看到交互提示，并按键触发对象响应。

## 2026.6.15
- 实现农田地块状态机:Raw → Tilled → Seeded → Mature → Tilled。
- 引入工具切换:锄头 / 水壶 / 种子 / 空手,通过 1/2/3/] 切换。
- `IToolHolder` 接口解耦地块和角色,为后续接入背包预留接口。
- `UTimeSubsystem` 时间桩 + Debug 跨天键 `]`,验证浇水推进生长规则。
- DMI 颜色实时表达地块状态。
## 2026.6.24
- 引入 `UCropDataAsset`(继承 `UPrimaryDataAsset`),作物的生长天数和阶段 Mesh 从地块字段迁到数据资产。
- 地块新增 `CropMesh` 子组件,从作物配置按 `GrowthProgress / GrowthDaysRequired` 比例切阶段 Mesh。
- `IToolHolder` 扩展 `GetCurrentSeed`,Character 加 `CurrentSeed` 占位字段;Step 5 接背包后切到 `UInventoryComponent`,地块侧零改动。
- 土地视觉职责简化:`PlotMesh` 只表达 Raw / `bWatered`,作物表达全交给 `CropMesh`。
- 新增作物只需在 `Content/Data/Crops/` 下复制资产并改字段,零 C++ 改动。

## 2026.6.27
- 替换角色为 `SKM_Farmer_male`,新建 `ABP_Farmer`(Locomotion 单状态 + `BS_Farmer` 一维混合空间,Speed 0-500)。
- Character 加 `ToolMesh` 子组件挂 `hand_r_weapon_socket`;蓝图 `TMap<EToolType, UStaticMesh*>` 填表驱动工具切换。
- 加 `TMap<EToolType, UAnimMontage*>` + `PlayToolUseMontage()`,按 E 触发对应工具 Montage(锄地 / 播种 / 浇水)。
- AnimGraph 加 `Slot 'DefaultSlot'`,Montage 与 Locomotion 解耦,无 Montage 时透传。
- 输入层 → 视觉层 → 逻辑层职责分离:Character 协调 Montage 播放 + 委托 `InteractionComponent` 做交互,组件保持对动画无感知。
- 新增 `UAnimNotifyToolHit`,在 Montage 挥击峰值帧调 `Character::OnToolHitNotify` 才真正调 `TryInteract` —— 视觉和逻辑同步到帧。
- `PlayToolUseMontage` 返回 bool;`None` 工具(空手收获)无 Montage 时走旧路径立即交互,避免逻辑卡死。

## 2026.7.16 — 第四轮:背包系统(Inventory)

**目标**:把"工具"泛化为"物品",引入 9 格热栏背包,工具 / 种子 / 产物统一走物品数据资产,替换掉之前硬编码切工具的逻辑。

- **物品体系统一**:新增 `UItemDataAsset` 基类(ItemId / Category / 堆叠属性),`UToolItemDataAsset`(ToolType / HeldMesh / UseMontage)与 `UCropDataAsset` 均归入其下;新增 `EItemCategory` 分类枚举(Misc / Tool / Seed / Produce)。
- **背包组件**:新增 `UInventoryComponent`(9 格 Slots、当前选中槽、AddItem / RemoveFromSlot / SelectSlot),配 `FInventorySlot` 槽结构与 `FDefaultLoadoutEntry` 初始配置,暴露 `OnInventoryChanged` / `OnSelectedSlotChanged` 两个委托。
- **接口重构**:`IToolHolder` 由 `GetCurrentTool / GetCurrentSeed` 改为 `GetCurrentItem / ConsumeCurrentItem / AwardItem` 三方法;Character 侧转发给背包实现。
- **作物数据升级**:`UCropDataAsset` 父类改为 `UItemDataAsset`,删除搬到基类的 CropId / DisplayName,新增 `ProduceItem`(收获产物)与 `UseMontage`。
- **角色 & 地块接入**:`AFarmLifeDemoCharacter` 删除旧工具 Map / Equip 输入,改为监听背包委托刷新手持;`AFarmPlotActor` 交互按当前物品类型分发(锄头翻地 / 种子种植并消耗 / 水壶浇水 / 成熟收获入背包)。
- **输入变更**:`1`~`9` 选背包槽,`` ` `` / `0` 清空手持;`E` 交互、`]` 推进天保持不变。
- **数据资产**:新建 `DA_Tool_Hoe`,迁移 `DA_Crop_Carrot`(回填 ItemId / ProduceItem 等)。

**已知遗留**:热栏 UI(WBP_Hotbar)尚未实现,当前靠屏幕 Debug 黄字显示;`DA_Tool_WateringCan`、`DA_Item_Carrot` 待补建。

## 2026.7.16 — 第四轮(续):热栏 UI（Hotbar）

- 新增两个 C++ UserWidget：
    - `UHotbarSlotWidget`（单格）：`BindWidget` 绑定 `Icon`(Image) / `CountText`(TextBlock) / `SelectionBorder`(Border)；`SetSlot()` 用 `SetBrushFromTexture(Item->Icon)` 填图标、堆叠数 >1 才显示数字、空槽隐藏；`SetSelected()` 改边框色做选中高亮。
    - `UHotbarWidget`（容器）：`NativeConstruct` 从 `GetOwningPlayerPawn()` 取 `UInventoryComponent` → 订阅 `OnInventoryChanged` / `OnSelectedSlotChanged` → 按 `SlotCount` 动态建格塞进 `SlotContainer`(HorizontalBox)→ 主动补一次全量刷新（初始广播早于 Widget 创建）；`NativeDestruct` 解绑。
- 蓝图侧：`WBP_HotbarSlot`（SizeBox 64×64 → SelectionBorder → Overlay → Icon + CountText）；`WBP_Hotbar`（Canvas → `SlotContainer` HorizontalBox，底部居中 + Size To Content），并把 `SlotWidgetClass` 指向 `WBP_HotbarSlot`。
- `FarmLifeDemoCharacter` 接线：`BeginPlay` 里 `CreateWidget<UHotbarWidget>` + `AddToViewport`；新增 `HotbarWidgetClass` / `HotbarWidget` 成员。
- 清理：删除 Tick 里的临时屏幕 Debug HUD，移除 `Tick` override，`bCanEverTick = false`。
- Build.cs：确认加入 `UMG` / `Slate` / `SlateCore` 依赖。
- 验证通过：PIE 底部热栏正常渲染；按 1~9 选中格边框变金黄；`DefaultLoadout` 配上 Slot0=DA_Tool_Hoe 后，选槽 0 按 E 成功锄地——整条 `E → 播 Montage → AnimNotify_ToolHit → OnToolHitNotify → TryInteract` 闭环确认无误。

### 已知遗留
- `OnDebugAdvanceDay` 仍是空壳，未接 `UTimeSubsystem`（GameInstanceSubsystem，地块已订阅其 `OnNewDay(int32)`）→ **按键切天数尚未实现**，待确认其"推进一天"方法名后补一行调用。
- 资产未建：`DA_Tool_WateringCan`、`DA_Item_Carrot`；`DefaultLoadout` 目前仅 Slot0=Hoe，建议补齐为 Slot0 锄头 / Slot1 水壶 / Slot2 萝卜种子×5。
- §7 十步 PIE 完整验收（开地→种→浇→收→萝卜堆叠）尚未跑完。
- 输入坑备忘：C++ 通过角色蓝图上的 `IA_*` 属性指针绑定动作，IMC 只负责"键→IA"，两处都要配；`DefaultLoadout` 为空会导致"能高亮但没物品"。
