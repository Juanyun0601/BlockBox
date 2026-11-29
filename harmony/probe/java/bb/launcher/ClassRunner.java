package bb.launcher;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.io.PrintStream;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;
import java.net.URL;
import java.net.URLClassLoader;
import java.util.ArrayList;
import java.util.List;

/**
 * 在常驻 JVM 里按「classpath + 主类」跑一个 Java 程序（加载器安装处理器就是这种形态）。
 *
 * 与 JarRunner 的区别：JarRunner 吃单个 jar 的 MANIFEST；这里吃 `-cp` 风格的 classpath 列表，
 * 对应 Forge/NeoForge 处理器 `java -cp a:b:c mainClass args…` 的调用方式。
 *
 * 输出：写一份到 -Dblockbox.capturefile 指定的文件（宿主导出给界面做进度），
 * 同时照旧走进程标准输出。
 *
 * 用法：GameBootstrap bb.launcher.ClassRunner <classpath> <mainClass> [参数...]
 */
public final class ClassRunner {

    public static void main(String[] args) {
        if (args == null || args.length < 2) {
            System.err.println("[ClassRunner] 用法: <classpath> <mainClass> [--capture=<file>] [参数...]");
            return;
        }

        final String classPath = args[0];
        final String mainClass = args[1];
        final List<String> childArgs = new ArrayList<String>();
        String capturePath = "";
        for (int i = 2; i < args.length; i++) {
            if (args[i].startsWith("--capture=")) {
                capturePath = args[i].substring("--capture=".length());
            } else {
                childArgs.add(args[i]);
            }
        }

        final String[] entries = classPath.split(File.pathSeparator);
        final URL[] urls = new URL[entries.length];
        try {
            for (int i = 0; i < entries.length; i++) {
                if (entries[i].isEmpty()) {
                    continue;
                }
                urls[i] = new File(entries[i]).toURI().toURL();
            }
        } catch (Exception e) {
            System.err.println("[ClassRunner] classpath 转 URL 失败: " + e);
            return;
        }

        PrintStream capture = openCapture(capturePath);
        System.out.println("[ClassRunner] mainClass=" + mainClass + " cpEntries=" + entries.length);

        boolean success = false;
        String failure = null;
        try {
            final URLClassLoader loader = new URLClassLoader(urls, null);
            final Class<?> clazz = Class.forName(mainClass, true, loader);
            final Method main = clazz.getMethod("main", String[].class);
            main.invoke(null, (Object) childArgs.toArray(new String[0]));
            System.out.println("[ClassRunner] main 正常返回");
            success = true;
        } catch (InvocationTargetException e) {
            final Throwable cause = e.getCause();
            if (cause != null && "bb.launcher.GameBootstrap$BlockedExit".equals(cause.getClass().getName())) {
                System.out.println("[ClassRunner] 程序调用了 System.exit，已被拦截");
                success = true;
            } else {
                System.err.println("[ClassRunner] main 抛异常: " + cause);
                if (cause != null) {
                    cause.printStackTrace();
                }
                failure = String.valueOf(cause);
            }
        } catch (Throwable t) {
            if ("bb.launcher.GameBootstrap$BlockedExit".equals(t.getClass().getName())) {
                System.out.println("[ClassRunner] 程序调用了 System.exit，已被拦截");
                success = true;
            } else {
                System.err.println("[ClassRunner] 运行失败: " + t);
                t.printStackTrace();
                failure = String.valueOf(t);
            }
        } finally {
            if (capture != null) {
                System.out.flush();
                System.err.flush();
                capture.close();
            }
        }

        // 失败要抛出去：宿主（JvmHost.RunClass）据此判定这次工具执行失败。
        // 否则「找不到主类」这类问题会被当成成功，后面的安装流程走错路。
        if (!success) {
            throw new RuntimeException("[ClassRunner] 执行失败: " + failure);
        }
    }

    /**
     * 把当前 System.out/err 再复制一份到 capture 文件。
     * 用文件而不是内存：宿主要能在程序运行期间就读到进度行。
     */
    private static PrintStream openCapture(String path) {
        if (path == null || path.isEmpty()) {
            path = System.getProperty("blockbox.capturefile", "");
        }
        if (path == null || path.isEmpty()) {
            return null;
        }
        try {
            final File file = new File(path);
            final File parent = file.getParentFile();
            if (parent != null && !parent.exists()) {
                parent.mkdirs();
            }
            final PrintStream fileOut = new PrintStream(new FileOutputStream(file, true), true, "UTF-8");
            final PrintStream originalOut = System.out;
            final PrintStream originalErr = System.err;
            System.setOut(new PrintStream(new Tee(originalOut, fileOut), true, "UTF-8"));
            System.setErr(new PrintStream(new Tee(originalErr, fileOut), true, "UTF-8"));
            return fileOut;
        } catch (IOException e) {
            System.err.println("[ClassRunner] 打开捕获文件失败: " + e);
            return null;
        }
    }

    private static final class Tee extends OutputStream {
        private final OutputStream a;
        private final OutputStream b;

        Tee(OutputStream a, OutputStream b) {
            this.a = a;
            this.b = b;
        }

        @Override
        public void write(int v) throws IOException {
            a.write(v);
            b.write(v);
        }

        @Override
        public void write(byte[] buf, int off, int len) throws IOException {
            a.write(buf, off, len);
            b.write(buf, off, len);
        }

        @Override
        public void flush() throws IOException {
            a.flush();
            b.flush();
        }
    }

    private ClassRunner() {
    }
}
