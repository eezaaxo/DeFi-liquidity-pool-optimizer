package defi;

/** Headless test: checks that Java receives correct answers from the C++ engine through JNI. */
public class BridgeSmokeTest {
    static int failed = 0, total = 0;

    static void check(boolean ok, String what) {
        total++;
        if (!ok) { failed++; System.out.println("  FAILED: " + what); }
    }

    public static void main(String[] args) {
        NativeBridge.nativeInit();

        String[] rows = NativeBridge.nativeRefresh(5, 1);
        check(rows.length == 5, "refresh returns 5 rows");
        double prev = Double.MAX_VALUE;
        for (String r : rows) {
            String[] f = r.split("\\|");
            check(f.length == 8, "row has 8 fields");
            double score = Double.parseDouble(f[3]);
            check(score <= prev, "scores are sorted");
            prev = score;
        }

        String[] w = NativeBridge.nativeQueryWindow(0, 24).split("\\|");
        double[] fees = NativeBridge.nativeSeries(0, 24, 0);
        double sum = 0;
        for (double d : fees) sum += d;
        check(Integer.parseInt(w[0]) == 24 && fees.length == 24, "window has 24 hours");
        check(Math.abs(Double.parseDouble(w[1]) - sum) < 1e-3 * Math.max(1, sum), "window fees equal the loop");

        String[] route = NativeBridge.nativeRoute("WBTC", "USDC");
        check(route[0].startsWith("WBTC>USDC|1|"), "fewest route is the direct pool");
        check(route[1].startsWith("WBTC>ETH>USDC|2|"), "cheapest route goes through ETH");
        check(NativeBridge.nativeRoute("WBTC", "NOPE")[0].equals("none"), "unknown token gives none");

        check(NativeBridge.nativeTokens().length == 7, "7 tokens");
        check(NativeBridge.nativePools().length == 10, "10 pools");

        String[] bench = NativeBridge.nativeBenchmark(20000);
        check(bench.length == 2, "benchmark has 2 rows");
        for (String b : bench) {
            String[] f = b.split("\\|");
            check(Double.parseDouble(f[1]) < Double.parseDouble(f[2]), "structure faster: " + f[0]);
        }

        check(NativeBridge.nativeUseLiveFeed(new String[]{"0|ETH|USDC|0.003|3000|1000000|3000|50000000"}), "live row accepted");
        check(!NativeBridge.nativeUseLiveFeed(new String[]{"bad"}), "bad live row rejected");
        check(NativeBridge.nativeFeedName().equals("Live API feed"), "feed switched");

        System.out.println("JNI smoke test: " + (total - failed) + "/" + total + " checks passed");
        System.exit(failed == 0 ? 0 : 1);
    }
}
