# ============================================================================
#  AI Forge 模组生成器 —— forge_mod_guide
#  给 AI 助手看的用法与写法说明
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')

$doc = @'
# AI Forge 模组生成器 · 用法

## 工具顺序（先看这个）

1. `forge_mod_init`：用户要写一个还不存在的新 Forge 模组时，先建工程。已经有工程时不要重复建。
2. `forge_mod_read`：改任何文件之前先读；先读 `build.gradle`、`gradle.properties`、`src/main/resources/META-INF/mods.toml`、主类和 `Config.java`。
3. `forge_mod_write`：写入完整文件；支持 `files`（文本）和 `files_base64`（图片等二进制）。
4. `forge_mod_build`：每次写完都构建。没构建成功就不要说"写好了"。
5. `forge_mod_install`：构建成功后再装进 Forge 实例。

Fabric 和 Forge 是两套工具，**不要混用**：Fabric 工程用 `fabric_mod_*`，Forge 工程用 `forge_mod_*`。工具会检查工程类型，混用会报错。用户说要写 Forge 模组时，不要先调用 `fabric_mod_init`。

## 大文件怎么传

工具参数由启动器写成临时 JSON 文件传给脚本，不再受系统环境变量 32KB 的限制。`forge_mod_write` 单文件上限 1MB、一批最多 8MB。大功能优先拆成多个 Java 类，别都堆在一个文件里。

## 目标版本、当前实例和 JDK

- 如果用户在设置里启用了工作区限制，工程目录（`dir`）和实例目录（`instance_path`）都必须在允许的目录范围内。`forge_mod_init` 不传 `dir` 时会建在启动器数据目录下的 `ai_forge_mod/projects`；遇到工作区限制错误时，问用户后改用允许目录里的 `dir`。
- `mc_version` 不填时用当前实例的游戏版本；当前实例是 Forge 且版本一致时，`forge_version` 会优先沿用实例里已经装好的 Forge 版本，否则查 Forge 官方推荐/最新版。
- 用户只说「写一个 Forge 模组」但没说版本时，先用 `get_current_instance` 或 `list_instances` 看看当前实例，不用猜版本。当前实例是 Fabric 时，可以按它的 Minecraft 版本写 Forge 模组，但安装时要换 Forge 实例。
- 构建需要和游戏版本对应的 JDK：1.20.1 / 1.20.4 要 JDK 17，1.20.6 / 1.21.x 要 JDK 21，26.x 要 JDK 25。ForgeGradle 的 MCP 阶段会强制使用这个版本的 JDK，只用较高的 JDK 是不行的。
- 找不到对应 JDK 时，`forge_mod_build` 默认会自动下载 Adoptium JDK（约 180MB，放在启动器数据目录的 `ai_jdks` 下）；第一次构建会因此多花几分钟。也可以传 `auto_download_jdk=false` 关闭自动下载，让用户自己安装。传了 `java_home` 时，那个 JDK 必须正好是需要的版本。
- 受支持的 Minecraft 版本会选 ForgeGradle 6 的 MDK 底包（1.20.1、1.20.4、1.20.6、1.21、1.21.1、1.21.4、1.21.5、1.21.8、1.21.11），再改到目标 Forge 版本。更新的版本会直接用对应 Forge 的 MDK，可能要求 JDK 25，构建前先看 `forge_mod_init` 的提醒。

## 工程长什么样

- `gradlew` / `gradlew.bat` / `gradle/wrapper/gradle-wrapper.jar`：Forge MDK 自带的 Gradle Wrapper，不能改。
- `build.gradle` + `settings.gradle`：ForgeGradle 构建；`settings.gradle` 已配好 Forge Maven，Gradle 下载地址已换成国内镜像。
- `gradle.properties`：`minecraft_version`、`forge_version`、`mod_id`、`mod_name`、`mod_version`、`mod_group_id`、`mod_authors`、`mod_description` 等。
- `src/main/resources/META-INF/mods.toml`：Forge 模组清单；`modLoader`、`loaderVersion`、`modId`、版本、作者、依赖都在这里。
- `src/main/resources/pack.mcmeta`：资源包格式。
- `src/main/java/<包名>/<主类>.java`：入口类，带 `@Mod`。
- `src/main/java/<包名>/Config.java`：官方 MDK 自带的配置示例；不需要可以删。
- `src/main/resources/<modid>.png`：模组图标，已在 `mods.toml` 里通过 `logoFile` 引用。
- `assets/<modid>/`、`data/<modid>/`：贴图、模型、语言文件、配方、战利品表等；路径和原版一致。

**工程是从官方 Forge MDK 改出来的，里面保留了 MDK 的示例代码（示例物品、方块、创造模式标签、配置、客户端事件等）和 Forge 的 LICENSE/CREDITS 文件。** 第一次改代码前先读 `ExampleMod.java` 和 `Config.java`；它们和当前的 Minecraft/Forge 版本是对得上的。可以把示例替换成自己的内容，也可以删掉不需要的示例。

## 映射和 API 名字

- Forge 工程默认用 Mojang 官方映射（`mapping_channel=official`），代码里是 `net.minecraft.*` 的名字：`ResourceLocation`、`Component`、`Item.Properties`、`BlockBehaviour.Properties`、`ServerPlayer`、`Level` 等。
- **不要用 Yarn 名字**（`Identifier`、`Text`、`Item.Settings`、`World`、`PlayerEntity` 等），那是 Fabric 的映射。也别从 Fabric 教程直接抄代码。
- 不同 Minecraft/Forge 版本的 Forge API 会变（比如 `FoodProperties`、`Item.Properties`、创造模式标签、事件类）。以生成的 MDK 示例为准；不确定就先按示例写，然后构建，让编译器报错。

## 常用写法（Forge）

主类结构（照生成的 MDK 主类；构造器签名以当前版本为准）：

```java
@Mod(MyMod.MODID)
public class MyMod {
    public static final String MODID = "mymod";

    public MyMod(FMLJavaModLoadingContext context) {
        IEventBus modEventBus = context.getModEventBus();
        ITEMS.register(modEventBus);
        MinecraftForge.EVENT_BUS.register(this);
    }
}
```

> 用 ForgeGradle 6 的 1.20.1 底包时，MDK 示例可能还是无参构造器里调用 `FMLJavaModLoadingContext.get().getModEventBus()`；较新的 MDK 用上面的构造器注入。先读生成的 `ExampleMod.java`/主类，按它的签名写，别把两种写法混在一起。

注册物品/方块用 `DeferredRegister`（1.20.1 的写法；新版本以 MDK 示例为准）：

```java
public static final DeferredRegister<Item> ITEMS =
        DeferredRegister.create(ForgeRegistries.ITEMS, MODID);
public static final RegistryObject<Item> RUBY =
        ITEMS.register("ruby", () -> new Item(new Item.Properties()));
```

创造模式标签：

```java
modEventBus.addListener((BuildCreativeModeTabContentsEvent event) -> {
    if (event.getTabKey() == CreativeModeTabs.INGREDIENTS) {
        event.accept(RUBY);
    }
});
```

事件用 `@SubscribeEvent`；把对象注册到 `MinecraftForge.EVENT_BUS` 或 mod event bus：

```java
@SubscribeEvent
public void onServerStarting(ServerStartingEvent event) {
    LOGGER.info("server starting");
}
```

命令用 `RegisterCommandsEvent`（在 `MinecraftForge.EVENT_BUS` 上监听）和 Brigadier 的 `Commands`；用 `ctx.getSource().sendSystemMessage(Component.literal("..."))` 回复命令来源。

客户端专用逻辑要放在 `@Mod.EventBusSubscriber(modid = MODID, bus = Mod.EventBusSubscriber.Bus.MOD, value = Dist.CLIENT)` 或同样带 `Dist.CLIENT` 标记的事件里，不要在服务端也执行的代码里直接引用客户端类。

配置用 `ForgeConfigSpec` / `ModConfigSpec`，照生成的 `Config.java` 写，再在构造器里 `context.registerConfig(ModConfig.Type.COMMON, Config.SPEC)`。

MinecraftForge 支持 Mixin，但需要额外在 `build.gradle` 里启用（MDK 里是注释着的 `renamer.enableMixinRefmaps` 等）。能不用就不用；绝大多数功能用事件和注册表就能做。

## 资源

- 贴图、模型、语言文件在 `src/main/resources/assets/<modid>/`，数据在 `src/main/resources/data/<modid>/`。
- 语言文件示例：`assets/<modid>/lang/en_us.json` 里的 `"item.<modid>.ruby": "Ruby"`。
- 物品模型示例：`assets/<modid>/models/item/ruby.json`，贴图放在 `assets/<modid>/textures/item/ruby.png`。
- 新增资源后重新构建；`README.txt`、`mods.toml`、`gradle.properties` 里的名字/版本/作者要与实际一致。

## 构建和安装

- `forge_mod_build` 实际运行 `gradlew build --console=plain --no-daemon`。第一次构建会下载 ForgeGradle、Minecraft 和 Forge 依赖，可能要几分钟到十几分钟；日志在工程的 `build-logs/`。
- 构建成功的判断看 Gradle 输出里的 `BUILD SUCCESSFUL`，不要只看退出码。失败时先读关键错误行和末尾日志，改完再构建。
- Forge 的最终模组 jar 在 `build/libs/`，**不要装 `-unobfuscated` 那个**；`forge_mod_install` 会自动选不带这个后缀的 jar，也可以传 `jar_name` 指定。
- 安装必须选 Forge 实例。Fabric/Quilt 实例装不了 Forge 模组，NeoForge 也不能直接装 Forge 模组；工具会拒绝。当前实例是 Fabric 时，可以用 `list_instances` 找 Forge 实例，或者让用户新建/下载一个 Forge 实例。
- 安装前工具会检查目标 Minecraft 版本和 Forge 大版本；版本不匹配会给提醒。装完重启游戏生效。
- 如果用户已经说了要装进哪个实例，直接用 `forge_mod_install`；没说时先问一句。

## 其他

- 如果用户要的是 Fabric 模组，改用 `fabric_mod_*`，不要在这个 Forge 工程上硬套。
- 工作区限制、实例目录限制和提示都按启动器设置来；报错时不要绕过限制，向用户说明并让其在允许目录里操作。
- 写代码前先读工程；改完必须构建；构建成功后再谈安装。
'@

Write-Output $doc
exit 0
