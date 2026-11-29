package bb.probe;

/**
 * 退出拦截的验证类：正常打印后调用 System.exit(7)。
 * 通过 GameBootstrap 启动时，宿主进程不应该跟着退出。
 */
public final class ExitProbe {

    public static void main(String[] args) {
        System.out.println("ExitProbe: 准备 System.exit(7)");
        System.out.flush();
        System.exit(7);
    }

    private ExitProbe() {
    }
}
