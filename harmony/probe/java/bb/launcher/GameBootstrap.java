package bb.launcher;

import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.io.PrintStream;
import java.io.UnsupportedEncodingException;
import java.lang.reflect.InvocationTargetException;
import java.lang.reflect.Method;

/**
 * 游戏启动外壳（进程内 JVM 专用）。
 *
 * 为什么需要它：Minecraft 退出时走的是 System.exit()。桌面端是子进程，退就退了；
 * 鸿蒙端 JVM 跑在启动器自己的进程里，System.exit 会把整个启动器一起带走。
 * 这里在调用游戏 main 之前装一个「退出拦截器」，把 exit 变成一次可捕获的异常，
 * 游戏 main 返回后正常收尾，启动器继续活着。
 *
 * 用法：bb.launcher.GameBootstrap <主类> [游戏参数...]
 * 需要 VM 参数 -Djava.security.manager=allow（JDK 17+ 默认不允许安装安全管理器）。
 */
public final class GameBootstrap {

    /** 被拦截到的退出码；-1 表示没有被拦截过。 */
    private static volatile int interceptedExitCode = -1;

    public static void main(String[] args) {
        if (args == null || args.length < 1) {
            System.err.println("[bootstrap] 用法: GameBootstrap <主类> [参数...]");
            return;
        }

        final String mainClass = args[0];
        final String[] gameArgs = new String[args.length - 1];
        System.arraycopy(args, 1, gameArgs, 0, gameArgs.length);

        final boolean guarded = installExitGuard();
        // 游戏日志重定向：进程内 JVM 的 stdout 不会经过 QProcess，宿主界面看不到，
        // 所以同时写一份到日志文件（宿主用 -Dblockbox.logfile=... 指定）。
        final String redirect = installLogRedirect();
        System.out.println("[bootstrap] mainClass=" + mainClass + " exitGuard=" + guarded + " log=" + redirect);

        try {
            Class<?> target = Class.forName(mainClass);
            Method mainMethod = target.getMethod("main", String[].class);
            mainMethod.invoke(null, (Object) gameArgs);
            System.out.println("[bootstrap] 游戏 main 正常返回");
        } catch (InvocationTargetException e) {
            Throwable cause = e.getCause();
            if (cause instanceof BlockedExit) {
                interceptedExitCode = ((BlockedExit) cause).code;
                System.out.println("[bootstrap] 拦截到 System.exit(" + interceptedExitCode + ")，按正常退出处理");
            } else {
                System.err.println("[bootstrap] 游戏 main 抛异常: " + cause);
                cause.printStackTrace();
            }
        } catch (ClassNotFoundException e) {
            System.err.println("[bootstrap] 找不到主类: " + mainClass);
        } catch (NoSuchMethodException e) {
            System.err.println("[bootstrap] 主类没有 main(String[]): " + mainClass);
        } catch (BlockedExit e) {
            interceptedExitCode = e.code;
            System.out.println("[bootstrap] 拦截到 System.exit(" + interceptedExitCode + ")，按正常退出处理");
        } catch (Throwable t) {
            System.err.println("[bootstrap] 启动失败: " + t);
            t.printStackTrace();
        }

        System.out.println("[bootstrap] 收尾，退出码=" + (interceptedExitCode >= 0 ? interceptedExitCode : 0));
    }

    /**
     * 把 System.out/err 同时写一份到日志文件。
     * 进程内 JVM 的 stdout 直接进应用日志，启动器的日志页拿不到，所以落文件最实用。
     * 路径由宿主用 -Dblockbox.logfile=... 指定；没指定就保持原样。
     */
    private static String installLogRedirect() {
        final String path = System.getProperty("blockbox.logfile", "");
        if (path == null || path.isEmpty()) {
            return "(未指定)";
        }
        try {
            final File file = new File(path);
            final File parent = file.getParentFile();
            if (parent != null && !parent.exists()) {
                parent.mkdirs();
            }
            final PrintStream fileOut = new PrintStream(new FileOutputStream(file, true), true, "UTF-8");
            final PrintStream originOut = System.out;
            final PrintStream originErr = System.err;
            System.setOut(new PrintStream(new TeeStream(originOut, fileOut), true, "UTF-8"));
            System.setErr(new PrintStream(new TeeStream(originErr, fileOut), true, "UTF-8"));
            return path;
        } catch (IOException e) {
            System.err.println("[bootstrap] 日志重定向失败: " + e);
            return "(失败: " + e.getMessage() + ")";
        }
    }

    /** 一份写两处：原 stdout（应用日志） + 日志文件。 */
    private static final class TeeStream extends OutputStream {
        private final OutputStream primary;
        private final OutputStream secondary;

        TeeStream(OutputStream primary, OutputStream secondary) {
            this.primary = primary;
            this.secondary = secondary;
        }

        @Override
        public void write(int b) throws IOException {
            primary.write(b);
            secondary.write(b);
        }

        @Override
        public void write(byte[] buffer, int offset, int length) throws IOException {
            primary.write(buffer, offset, length);
            secondary.write(buffer, offset, length);
        }

        @Override
        public void flush() throws IOException {
            primary.flush();
            secondary.flush();
        }
    }

    private static boolean installExitGuard() {        try {
            System.setSecurityManager(new ExitGuard());
            return true;
        } catch (Throwable t) {
            // JDK 24+ 已不允许安装安全管理器；此时只能退化成「不拦截」，
            // 由宿主在启动参数里给出提示，别让用户以为游戏自己崩了。
            System.err.println("[bootstrap] 无法安装退出拦截: " + t);
            return false;
        }
    }

    private static final class ExitGuard extends SecurityManager {
        @Override
        public void checkExit(int status) {
            super.checkExit(status);
            throw new BlockedExit(status);
        }

        @Override
        public void checkPermission(java.security.Permission perm) {
            // 只拦退出，其余权限一律放行（游戏需要大量系统调用）
        }

        @Override
        public void checkPermission(java.security.Permission perm, Object context) {
        }
    }

    /** 用 RuntimeException 而不是 Error：让游戏/框架的 catch 能按普通异常处理。 */
    static final class BlockedExit extends RuntimeException {
        final int code;

        BlockedExit(int code) {
            super("System.exit(" + code + ") intercepted");
            this.code = code;
        }
    }

    private GameBootstrap() {
    }
}
