# ============================================================================
#  AI Fabric 模组生成器 —— fabric_mod_guide
#  给 AI 助手看的用法与写法说明
# ============================================================================

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'lib/bb.ps1')

$doc = @'
# AI Fabric 模组生成器 · 用法

## 工具顺序（先看这个）

1. `fabric_mod_init`：用户要写一个还不存在的新模组时，先建工程。已经有工程时不要重复建。
2. `fabric_mod_read`：改任何文件之前先读；先读 `build.gradle`、`gradle.properties`、`src/main/resources/fabric.mod.json` 和入口类。
3. `fabric_mod_write`：写入完整文件；支持 `files`（文本）和 `files_base64`（图片等二进制）。
4. `fabric_mod_build`：每次写完都构建。没构建成功就不要说"写好了"。
5. `fabric_mod_install`：构建成功后再装进实例。用户没说要装时，可以先问一句；用户已经说"装进去"就直接装。

工程和目标版本是 AI 选的，但用户是最终决定者：不确定 Mod 版本、模组 id、要不要装进实例时，用 `ask_user` 问清楚。

## 大文件怎么传

工具参数由启动器写成临时 JSON 文件传给脚本，不再受系统环境变量 32KB 的限制。`fabric_mod_write` 单文件上限 1MB、一批最多 8MB：

- 常规大小可以一次写完整；
- 特别大的文件可以先把前半段写进去，后面用 `append=true` 分段追加，出错时更好定位；
- 大功能优先拆成多个 Java 类，别都堆在一个文件里。

## 目标版本和当前实例

- 如果用户在设置里启用了工作区限制，工程目录（`dir`）和实例目录（`instance_path`）都必须在允许的目录范围内。`fabric_mod_init` 不传 `dir` 时默认建在启动器数据目录下，可能不在允许范围内；遇到工作区限制错误时，向用户确认后改用允许目录里的 `dir`。
- `mc_version` 不填时会用方块盒子当前实例的游戏版本；没有当前实例才用最新稳定版。
- 目标游戏版本和当前实例一致时，Fabric Loader、Fabric API 会优先用实例里已经装好的版本，这样建出来的模组能直接装进这个实例。只有实例里没有、或者目标不是这个实例时，才去查最新版本。
- 用户只说「写一个模组」但没说版本时，先用 `get_current_instance` 或 `list_instances` 看看当前实例，不用猜版本。

## 工程长什么样

- `gradle.properties`：`minecraft_version`、`loader_version`、`yarn_mappings`（Yarn 时）、`fabric_api_version`、`version`、`group`。
- `build.gradle`：Fabric Loom 构建脚本，依赖 Minecraft、Fabric Loader、Fabric API。
- `src/main/resources/fabric.mod.json`：模组清单；入口类、依赖、Mixin 配置都登记在这里。
- `src/main/java/<包名>/<模组名>Mod.java`：主入口；客户端入口在同一个包下的 `...ModClient.java`。
- `src/main/resources/assets/<modid>/`：贴图、模型、语言文件。
- `src/main/resources/data/<modid>/`：配方、战利品表、进度等数据。
- `gradlew` / `gradlew.bat` / `gradle/wrapper/gradle-wrapper.jar`：构建工具，不能改。
- `gradle/wrapper/gradle-wrapper.properties`：Gradle 下载地址；只有下载 Gradle 失败时才需要改里面的 `distributionUrl`。

默认包名是 `com.example.<mod_id>`（连字符换成下划线），入口类名由 mod_id 自动生成。

## 映射（代码里类和方法叫什么）

- `fabric_mod_init` 的 `mappings` 默认是 `yarn`，大多数 Fabric 教程和 Fabric API 示例都用 Yarn 的名字。
- 传 `mappings=mojmap` 会改用 Mojang 官方映射，适合看 Mojang 文档或 Forge 迁移过来的代码。
- Minecraft 26.x 起官方已不再混淆，`fabric_mod_init` 会自动不用映射；这时直接用 `net.minecraft.*` 的 Mojang 名字。
- 同一个工程只用一种映射。别在 Yarn 工程里抄 Mojmap 代码（反过来也一样）。

常见对应关系（左边 Yarn，右边 Mojang）：

| Yarn | Mojang |
| --- | --- |
| `Identifier.of(ns, path)` | `ResourceLocation.fromNamespaceAndPath(ns, path)` |
| `Text` / `MutableText` | `Component` / `MutableComponent` |
| `Item.Settings` | `Item.Properties` |
| `AbstractBlock.Settings` | `BlockBehaviour.Properties` |
| `World` / `ServerWorld` | `Level` / `ServerLevel` |
| `PlayerEntity` / `ServerPlayerEntity` | `Player` / `ServerPlayer` |
| `Registries` / `Registry` | `BuiltInRegistries` / `Registry` |

## Java 版本

构建工具会按 `minecraft_version` 自动选释放版本：

- 1.16 及更早：Java 8
- 1.17：Java 16
- 1.18–1.20.4：Java 17
- 1.20.5–1.21.x：Java 21
- 26.x（官方不再混淆的新版本号）：Java 25

- 构建工具（Loom）：1.21 及更早的工程用 Loom 1.15.5，运行 Gradle 需要 JDK 21；26.x 工程用 Loom 1.20，连 Gradle 本身也要求 JDK 25。编译目标仍是上面按 Minecraft 版本选的 Java 版本。

`fabric_mod_build` 会自动找一台够用的 JDK；找不到或用户想指定时传 `java_home`。错误里出现 `invalid source release` 或 `requires at least JVM runtime version 25` 就是 JDK 太旧。

## 代码示例（Yarn，1.20.1–1.21.1 适用）

### 注册物品

```java
import net.fabricmc.fabric.api.itemgroup.v1.ItemGroupEvents;
import net.minecraft.item.Item;
import net.minecraft.item.ItemGroups;
import net.minecraft.registry.Registries;
import net.minecraft.registry.Registry;
import net.minecraft.util.Identifier;

public static final Item RUBY = Registry.register(
    Registries.ITEM,
    Identifier.of(MOD_ID, "ruby"),
    new Item(new Item.Settings()));

static {
    ItemGroupEvents.modifyEntriesEvent(ItemGroups.INGREDIENTS)
        .register(entries -> entries.add(RUBY));
}
```

物品还需要 `assets/<modid>/models/item/ruby.json` 和语言文件；没贴图也能编译，但游戏里会是紫黑块。

### 注册方块

```java
import net.minecraft.block.AbstractBlock;
import net.minecraft.block.Block;
import net.minecraft.item.BlockItem;
import net.minecraft.item.Item;

public static final Block RUBY_BLOCK = Registry.register(
    Registries.BLOCK,
    Identifier.of(MOD_ID, "ruby_block"),
    new Block(AbstractBlock.Settings.create().strength(4.0f).requiresTool()));
public static final Item RUBY_BLOCK_ITEM = Registry.register(
    Registries.ITEM,
    Identifier.of(MOD_ID, "ruby_block"),
    new BlockItem(RUBY_BLOCK, new Item.Settings()));
```

方块要配 blockstate / 方块模型 / 物品模型 / 贴图 / 掉落表，缺资源不会编译失败，但进游戏会缺模型或挖了不掉东西。

### 命令

```java
import net.fabricmc.fabric.api.command.v2.CommandRegistrationCallback;
import net.minecraft.server.command.CommandManager;
import net.minecraft.text.Text;

CommandRegistrationCallback.EVENT.register((dispatcher, registryAccess, environment) ->
    dispatcher.register(CommandManager.literal("hello")
        .executes(context -> {
            context.getSource().sendFeedback(() -> Text.literal("你好！"), false);
            return 1;
        })));
```

### 事件

```java
import net.fabricmc.fabric.api.event.lifecycle.v1.ServerTickEvents;

ServerTickEvents.END_SERVER_TICK.register(server -> {
    // 每 tick 一次
});
```

玩家右键方块用 `UseBlockCallback`，物品右键用 `UseItemCallback`，方块被挖掉用 `PlayerBlockBreakEvents.AFTER`。

### 客户端按键

客户端功能写在 `...ModClient` 的 `onInitializeClient()` 里，不要放进主入口的 `onInitialize()`：

```java
import net.fabricmc.fabric.api.client.event.lifecycle.v1.ClientTickEvents;
import net.fabricmc.fabric.api.client.keybinding.v1.KeyBindingHelper;
import net.minecraft.client.option.KeyBinding;
import net.minecraft.client.util.InputUtil;
import org.lwjgl.glfw.GLFW;

KeyBinding key = KeyBindingHelper.registerKeyBinding(new KeyBinding(
    "key." + MOD_ID + ".trigger",
    InputUtil.Type.KEYSYM,
    GLFW.GLFW_KEY_R,
    "category." + MOD_ID));

ClientTickEvents.END_CLIENT_TICK.register(client -> {
    while (key.wasPressed()) {
        // 按键按下了
    }
});
```

### Mixin

Mixin 类放在 `src/main/java/<包名>/mixin/`，并新建 `src/main/resources/<modid>.mixins.json`：

```json
{
  "required": true,
  "package": "com.example.mymod.mixin",
  "compatibilityLevel": "JAVA_21",
  "mixins": ["MyMixin"],
  "injectors": { "defaultRequire": 1 }
}
```

然后把它登记进 `fabric.mod.json` 的 `"mixins": ["<modid>.mixins.json"]`。`compatibilityLevel` 按 Java 版本写 `JAVA_17` / `JAVA_21` / `JAVA_25`。refmap 由 Loom 自动生成，不要手改。Mixin 的 target 类名和方法签名必须和当前版本完全一致；拿不准就先别用 Mixin。

## 版本差异与查证

- 同一个 API 在 1.20.1、1.21.1、1.21.4 之间可能改名或改参数（例如方块设置、命令回调、客户端按键分类）。拿不准时用 `web_search` / `fetch_webpage` 查 Fabric 官方文档（docs.fabricmc.net）或对应版本的 Fabric API 源码，再以 `fabric_mod_build` 的编译结果为准。
- 不要凭记忆写冷门 API；先写最直接的实现，让编译器告诉你哪里不对。
- 构建报错里的 `cannot find symbol` 多半是映射/版本不对或漏了 import；`NoSuchMethodError` 一般是运行时版本和编译时依赖不一致。

## 构建与安装

- 第一次构建要从网上下载 Minecraft、映射和依赖，可能几百 MB，需要几分钟。工具默认最多等 1200 秒。
- Gradle 发行包默认从华为云镜像下载；如果构建日志里是下载 Gradle 超时或校验失败，检查网络，或把 `gradle/wrapper/gradle-wrapper.properties` 的 `distributionUrl` 换成官方地址（`https://services.gradle.org/distributions/gradle-<版本>-bin.zip`）或别的镜像，只要改这一行。换地址后如果还带 `distributionSha256Sum` 校验行，要一起换成对应版本的 SHA-256。
- 产物在 `build/libs/<modid>-<version>.jar`；如果以后自己加了源码包，`-sources.jar` 不要装。
- `fabric_mod_install` 默认装进方块盒子当前实例；也可以传 `instance_path`。实例不是 Fabric 时会拒绝，确实要装才传 `force=true`。
- 模组依赖 Fabric API 时，实例里必须有匹配游戏版本的 Fabric API；安装工具会检查并提醒。
- 用户改了一行代码也要重新 build，再 install；不重新复制旧 jar 就会装到旧版本。

## 安全与边界

- 写文件只能用 `fabric_mod_write` 的相对路径；不要试图改 `gradlew`、`gradle/wrapper/`、`build/`，工具会拒绝。
- 不要在代码里写死用户的电脑路径、账户令牌或别人的服务器地址。
- 用户要的是作弊、外挂、绕过正版验证或破坏服务器时，不写这类模组。
- 只做用户要求的功能，不要顺手重构无关代码或改依赖版本。
'@

Write-Output $doc
exit 0
