# ============================================================================
#  AI NeoForge 模组生成器 —— neoforge_mod_guide
#  给 AI 助手看的用法与写法说明
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')

$doc = @'
# AI NeoForge 模组生成器 · 用法

## 工具顺序（先看这个）

1. `neoforge_mod_init`：用户要写一个还不存在的新 NeoForge 模组时，先建工程。已经有工程时不要重复建。
2. `neoforge_mod_read`：改任何文件之前先读；先读 `build.gradle`、`gradle.properties`、模组清单模板和主类。
3. `neoforge_mod_write`：写入完整文件；支持 `files`（文本）和 `files_base64`（图片等二进制）。
4. `neoforge_mod_build`：每次写完都构建。没构建成功就不要说"写好了"。
5. `neoforge_mod_install`：构建成功后再装进 NeoForge 实例。

Fabric / Forge / NeoForge 是三套工具，**不要混用**：Fabric 用 `fabric_mod_*`，Forge 用 `forge_mod_*`，NeoForge 用 `neoforge_mod_*`。工具会检查工程类型，混用会报错。

## 支持的游戏版本

- 本工具支持 Minecraft **1.21.1** 及以上（1.21.1 已实测；1.21.11、26.x 等新版本用同一套 ModDevGradle 流程）。1.20.x 和 1.21.0 请改用 Forge。
- 1.21.1–1.21.x → 目标 Java 21，模组清单文件名 `neoforge.mods.toml`，主类构造器是 `IEventBus, ModContainer`。
- 26.1+ → 目标 Java 25。
- `mc_version` 不填时优先用当前实例的游戏版本；当前实例低于 1.21.1 或没有 NeoForge 版本时会报错，需要向用户确认一个 1.21.1+ 的目标版本。用户没有指定版本时先看当前实例/实例列表，不要猜。
- `neoforge_version` 不填时：当前实例是同一 MC 的 NeoForge 实例，优先沿用它的版本；否则用 NeoForge 官方列表里该 MC 的最新稳定版（只有 beta 时用最新 beta）。

## 目标版本和 JDK

- 如果用户在设置里启用了工作区限制，工程目录（`dir`）和实例目录（`instance_path`）都必须在允许的目录范围内。`neoforge_mod_init` 不传 `dir` 时会建在启动器数据目录下的 `ai_neoforge_mod/projects`；遇到工作区限制错误时，问用户后改用允许目录里的 `dir`。
- 当前工程的 toolchain 与目标 Java 一致；`neoforge_mod_build` 会找完全匹配的 JDK。1.21.1–1.21.x 要 JDK 21，26.1+ 要 JDK 25。
- 本机没有对应 JDK 时，`neoforge_mod_build` 默认会自动下载 Adoptium JDK（约 180MB，放到启动器数据目录的 `ai_jdks`）；传 `auto_download_jdk=false` 可关闭。传了 `java_home` 时，那个 JDK 必须正好是项目工具链的版本（1.21.x 是 21）。
- 第一次构建会下载 NeoForge、Minecraft，并用 NeoForm 处理/反编译，**可能很久**（官方文档说可能接近一小时）。`neoforge_mod_build` 默认给 1800 秒，最多可传 3600 秒；构建慢时不要误判为卡死，可以看工程里 `build-logs/` 的日志。用户没耐心时先说明第一次构建要久一点。

## 工程长什么样

- `gradlew` / `gradlew.bat` / `gradle/wrapper/gradle-wrapper.jar`：Gradle 9.2.1 Wrapper，不能改；`gradle-wrapper.properties` 已换成国内镜像。
- `build.gradle`：ModDevGradle 构建，已配好国内镜像；包含 `generateModMetadata`，把 `src/main/templates` 里的模组清单展开到构建目录。
- `settings.gradle`：Gradle 插件仓库（ForgeCDN 镜像 + Gradle Plugin Portal）。
- `gradle.properties`：`minecraft_version`、`minecraft_version_range`、`neo_version`、`mod_id`、`mod_name`、`mod_license`、`mod_version`、`mod_group_id`、`mod_authors`、`mod_description` 等。
- `src/main/templates/META-INF/neoforge.mods.toml`：**模组清单模板**；改模组名、版本、作者、依赖、`logoFile` 等要改这里，不要改 `build/generated/...` 里的生成结果。
- `src/main/java/<包名>/<主类>.java`：NeoForge 入口类（`@Mod`）。
- `src/main/resources/<modid>.png`：模组图标，清单里的 `logoFile` 引用它。
- `src/main/resources/assets/<modid>/`、`src/main/resources/data/<modid>/`：贴图、模型、语言文件、配方、战利品表等。
- 生成的工程是**最小骨架**，没有示例物品/方块；物品、方块、事件、配置等需要自己写（下面有示例）。需要准确 API 时查 NeoForge 官方文档（docs.neoforged.net）或联网查对应版本。

## 入口类和版本差异

`@Mod` 来自 `net.neoforged.fml.common.Mod`。本工具生成的 1.21.1+ 主类构造器注入 `IEventBus, ModContainer`：

```java
// 本工具 1.21.1+ 的骨架
@Mod(MyMod.MODID)
public class MyMod {
    public static final String MODID = "mymod";
    public static final Logger LOGGER = LogUtils.getLogger();

    public MyMod(IEventBus modEventBus, ModContainer modContainer) {
        // 注册物品、方块、配置、事件；modEventBus 用 mod 事件总线
    }
}
```

游戏事件总线是 `NeoForge.EVENT_BUS`（不是 `MinecraftForge.EVENT_BUS`），`@SubscribeEvent` 来自 `net.neoforged.bus.api.SubscribeEvent`。mod 生命周期事件用构造器里的 `modEventBus`。

## 常用写法（NeoForge 1.21.1+）

注册物品/方块（NeoForge 的 `DeferredRegister` 辅助类，比 Forge 更简洁）：

```java
public static final DeferredRegister.Blocks BLOCKS = DeferredRegister.createBlocks(MODID);
public static final DeferredRegister.Items ITEMS = DeferredRegister.createItems(MODID);

public static final DeferredBlock<Block> RUBY_BLOCK = BLOCKS.registerSimpleBlock(
        "ruby_block", BlockBehaviour.Properties.of().strength(3f));
public static final DeferredItem<BlockItem> RUBY_BLOCK_ITEM =
        ITEMS.registerSimpleBlockItem("ruby_block", RUBY_BLOCK);
public static final DeferredItem<Item> RUBY =
        ITEMS.registerSimpleItem("ruby", new Item.Properties());

// 在构造器里：
// BLOCKS.register(modEventBus);
// ITEMS.register(modEventBus);
```

创造模式标签（`Registries.CREATIVE_MODE_TAB`）：

```java
public static final DeferredRegister<CreativeModeTab> CREATIVE_TABS =
        DeferredRegister.create(Registries.CREATIVE_MODE_TAB, MODID);
public static final DeferredHolder<CreativeModeTab, CreativeModeTab> TAB =
        CREATIVE_TABS.register("main", () -> CreativeModeTab.builder()
                .title(Component.translatable("itemGroup.mymod"))
                .icon(() -> RUBY.get().getDefaultInstance())
                .displayItems((params, output) -> output.accept(RUBY.get()))
                .build());
// 构造器里 CREATIVE_TABS.register(modEventBus);
```

事件：

```java
@SubscribeEvent
public void onServerStarting(ServerStartingEvent event) {
    LOGGER.info("server starting");
}
// 构造器里：NeoForge.EVENT_BUS.register(this);
```

命令用 `RegisterCommandsEvent`（在 `NeoForge.EVENT_BUS` 上监听）和 Brigadier `Commands`；用 `ctx.getSource().sendSystemMessage(Component.literal("..."))` 回复。聊天/翻译键用 `Component.translatable(...)`。

配置用 `ModConfigSpec` / `ModContainer.registerConfig(ModConfig.Type.COMMON, Config.SPEC)`（构造器里有 `modContainer`）。配置界面可以留给客户端扩展点；不需要配置时不用加。

客户端代码放在带 `Dist.CLIENT` 的类里：1.21.1 起用 `@Mod(value = MODID, dist = Dist.CLIENT)` 和 `@EventBusSubscriber(modid = MODID, value = Dist.CLIENT)`。不要从服务端会执行的代码里直接引用客户端类。

Mixin：NeoForge 支持，但需要额外的 mixin 配置、依赖和清单里的 `[[mixins]]`；能不用就不用。1.21.10+ 的方块/物品属性构造器改成了 lambda（如 `p -> p.strength(3f)`），不确定时以当前版本文档为准；改完一定要构建验证。

## 资源

- 贴图/模型/语言在 `src/main/resources/assets/<modid>/`，数据在 `src/main/resources/data/<modid>/`。
- 物品模型：`assets/<modid>/models/item/ruby.json`；贴图：`assets/<modid>/textures/item/ruby.png`；语言：`assets/<modid>/lang/en_us.json`，键如 `"item.<modid>.ruby": "Ruby"`。
- 模组图标：`src/main/resources/<modid>.png`；清单里的 `logoFile` 是 `<modid>.png`。
- 新增资源后重新构建。

## 模组清单

- 1.21.1+：`src/main/templates/META-INF/neoforge.mods.toml`，不写 `modLoader`/`loaderVersion`。
- `[[mods]]` 里有 `modId`、`version`、`displayName`、`authors`、`description`、`logoFile`；依赖块要求 `neoforge` 和 `minecraft`，版本范围分别用 `${neo_version}` 和 `${minecraft_version_range}`。
- 改清单时改模板文件，然后构建；`generateModMetadata` 会展开 `${...}`。不要直接改 `build/generated/sources/modMetadata`，下次构建会被覆盖。

## 构建

- `neoforge_mod_build` 实际运行 `gradlew build --console=plain --no-daemon`。第一次会下载/处理 Minecraft 和 NeoForge，可能很久；日志在工程的 `build-logs/`。
- 构建脚本已经配好国内镜像（ForgeCDN 的 NeoForge 仓库、Mojang 库走 BMCLAPI、Maven Central）；如果仍然遇到下载失败，先看日志里是哪个 URL，再调整 `settings.gradle` / `build.gradle` 的仓库。
- 构建成功看 `BUILD SUCCESSFUL`，不要只看退出码。失败时读关键错误行和日志末尾，改完再构建。
- 最终模组 jar 在 `build/libs/`，通常是不带 `-sources` 的 jar；`neoforge_mod_install` 会自动挑。

## 安装

- 必须装进 **NeoForge 实例**；Fabric/Quilt、Forge 实例都不能装 NeoForge 模组，工具会拒绝（除非 `force=true` 硬装）。
- 安装时会检查 Minecraft 版本和 NeoForge 版本；工程要求的 NeoForge 版本比实例高时会给提醒。
- 当前实例是 Fabric/Forge 时，先用 `list_instances` 找 NeoForge 实例，或者问用户要不要新建/下载一个。安装后重启游戏生效。
- 用户没明确要求安装时，构建成功后可以先问一句要不要装进实例。

## 其他

- 用户要的是 Fabric 或 Forge 模组时，改用对应工具，不要在这个 NeoForge 工程上硬套。
- 目标版本低于 1.21.1 时，说明 NeoForge 工具链不支持，并建议改用 Forge（1.20.x 和 1.21.0 可以写 Forge 模组）。
- 写代码前先读工程；改完必须构建；构建成功后再谈安装。
'@

Write-Output $doc
exit 0
