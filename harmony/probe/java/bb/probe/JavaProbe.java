package bb.probe;

import java.util.Properties;

/**
 * 设备侧 JVM 自检类。
 *
 * 在鸿蒙上通过进程内 JVM（JNI_CreateJavaVM）加载并执行，用来回答三个问题：
 *   1. 这套 ohos JDK 到底能不能起来（版本 / 架构 / java.home 是否指向设备上的目录）；
 *   2. 是 JIT 还是纯解释执行（同一段计算在两种模式下的耗时差好几个数量级）；
 *   3. 内存与线程模型是否正常（默认堆、可用处理器数）。
 *
 * 用法：Main-Class 直接指定 bb.probe.JavaProbe，参数可选 "--bench"。
 */
public final class JavaProbe {

    private static final long BENCH_ITERATIONS = 30_000_000L;

    public static void main(String[] args) {
        Properties props = System.getProperties();
        System.out.println("==== BlockBox JVM 自检 ====");
        print(props, "java.version");
        print(props, "java.vendor");
        print(props, "java.vm.name");
        print(props, "java.vm.version");
        print(props, "java.vm.info");
        print(props, "os.arch");
        print(props, "os.name");
        print(props, "os.version");
        print(props, "java.home");
        print(props, "java.class.path");
        print(props, "java.library.path");
        print(props, "file.encoding");
        print(props, "sun.jnu.encoding");
        System.out.println("availableProcessors=" + Runtime.getRuntime().availableProcessors());
        System.out.println("maxMemory=" + (Runtime.getRuntime().maxMemory() >> 20) + "MB");
        System.out.println("totalMemory=" + (Runtime.getRuntime().totalMemory() >> 20) + "MB");

        boolean bench = args != null && args.length > 0 && "--bench".equals(args[0]);
        if (bench) {
            runBenchmark();
        }

        System.out.println("JVM_PROBE_OK");
    }

    private static void print(Properties props, String key) {
        System.out.println(key + "=" + props.getProperty(key, "(null)"));
    }

    /**
     * 一段只含浮点运算的死循环：解释执行时会慢到秒级甚至更久，JIT 生效后通常在百毫秒级。
     * 两个数量级的差距足以判断设备上到底有没有 JIT。
     */
    private static void runBenchmark() {
        long start = System.nanoTime();
        double acc = 0.0;
        for (long i = 0; i < BENCH_ITERATIONS; i++) {
            acc += Math.sqrt(i % 1024) * 0.5;
        }
        long costMs = (System.nanoTime() - start) / 1_000_000L;
        System.out.println("bench.iterations=" + BENCH_ITERATIONS);
        System.out.println("bench.costMs=" + costMs);
        System.out.println("bench.acc=" + acc);
        System.out.println("bench.verdict=" + (costMs < 3000 ? "JIT 可用（快）" : "疑似解释执行（慢）"));
    }

    private JavaProbe() {
    }
}
