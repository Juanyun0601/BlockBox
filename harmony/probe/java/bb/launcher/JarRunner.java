package bb.launcher;

import java.io.File;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;
import java.net.URL;
import java.net.URLClassLoader;
import java.util.ArrayList;
import java.util.List;
import java.util.jar.Attributes;
import java.util.jar.JarFile;
import java.util.jar.Manifest;

/**
 * 进程内运行一个可执行 jar（Forge / Fabric / NeoForge 安装器都长这样）。
 *
 * 为什么需要它：桌面端是 `java -jar xxx-installer.jar --installClient`，鸿蒙不能 exec，
 * 只能在本进程里开 JVM。这里负责三件事：
 *   1. 从 jar 的 MANIFEST 读 Main-Class（不同加载器名字不一样，不能写死）；
 *   2. 用只包含这个 jar 的类加载器调用 main，避免和启动器自己的类互相污染；
 *   3. 把 System.exit 交给外层的 GameBootstrap 拦截器处理（安装器结束时经常直接 exit）。
 *
 * 用法：GameBootstrap bb.launcher.JarRunner <jar 路径> [安装器参数...]
 */
public final class JarRunner {

    public static void main(String[] args) {
        if (args == null || args.length < 1) {
            System.err.println("[JarRunner] 用法: <jar 路径> [参数...]");
            return;
        }

        final String jarPath = args[0];
        final List<String> childArgs = new ArrayList<String>();
        for (int i = 1; i < args.length; i++) {
            childArgs.add(args[i]);
        }

        final File jarFile = new File(jarPath);
        if (!jarFile.isFile()) {
            System.err.println("[JarRunner] 找不到 jar: " + jarPath);
            return;
        }

        String mainClass;
        try {
            final JarFile jar = new JarFile(jarFile);
            try {
                final Manifest manifest = jar.getManifest();
                if (manifest == null) {
                    System.err.println("[JarRunner] jar 没有 MANIFEST: " + jarPath);
                    return;
                }
                mainClass = manifest.getMainAttributes().getValue(Attributes.Name.MAIN_CLASS);
            } finally {
                jar.close();
            }
        } catch (Exception e) {
            System.err.println("[JarRunner] 读取 MANIFEST 失败: " + e);
            return;
        }

        if (mainClass == null || mainClass.isEmpty()) {
            System.err.println("[JarRunner] MANIFEST 里没有 Main-Class: " + jarPath);
            return;
        }

        System.out.println("[JarRunner] jar=" + jarPath + " mainClass=" + mainClass + " args=" + childArgs);

        try {
            final URL url = jarFile.toURI().toURL();
            // parent 用平台加载器：安装器自己带依赖，但不能看到启动器的类
            final URLClassLoader loader = new URLClassLoader(new URL[] {url},
                    ClassLoader.getSystemClassLoader().getParent());
            final Class<?> clazz = Class.forName(mainClass, true, loader);
            final Method main = clazz.getMethod("main", String[].class);
            main.invoke(null, (Object) childArgs.toArray(new String[0]));
            System.out.println("[JarRunner] main 正常返回");
        } catch (InvocationTargetException e) {
            final Throwable cause = e.getCause();
            if (cause != null && "bb.launcher.GameBootstrap$BlockedExit".equals(cause.getClass().getName())) {
                System.out.println("[JarRunner] 安装器调用了 System.exit，已被拦截");
                return;
            }
            System.err.println("[JarRunner] main 抛异常: " + cause);
            if (cause != null) {
                cause.printStackTrace();
            }
        } catch (Throwable t) {
            // 包含 GameBootstrap$BlockedExit 直接抛出的情况
            if ("bb.launcher.GameBootstrap$BlockedExit".equals(t.getClass().getName())) {
                System.out.println("[JarRunner] 安装器调用了 System.exit，已被拦截");
                return;
            }
            System.err.println("[JarRunner] 运行失败: " + t);
            t.printStackTrace();
        }
    }

    private JarRunner() {
    }
}
