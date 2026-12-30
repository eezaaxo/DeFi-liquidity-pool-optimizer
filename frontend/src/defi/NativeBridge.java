package defi;

/**
 * NativeBridge: the Java side of the JNI bridge.
 * Every method below is implemented in C++ (backend/jni_bridge.cpp).
 * Rows are returned as strings whose fields are separated by '|'.
 */
public final class NativeBridge {
    static {
        System.loadLibrary("defi_engine");   // libdefi_engine.so / defi_engine.dll / libdefi_engine.dylib
    }

    private NativeBridge() { }

    /** Create the C++ engine with the built-in simulator. */
    public static native void nativeInit();

    /** Fetch new data and return the top k strategies: rank|poolId|pair|score|apr|volatility|tvl|fee */
    public static native String[] nativeRefresh(int k, int riskProfile);

    /** Statistics of the last lastK hours: buckets|fees|volume|high|low */
    public static native String nativeQueryWindow(int poolId, int lastK);

    /** Raw values of the last lastK hours. metric: 0 = fees, 1 = price, 2 = volume */
    public static native double[] nativeSeries(int poolId, int lastK, int metric);

    /** Two routes: { fewest swaps, lowest fee }, each "A>B>C|hops|totalFee" or "none". */
    public static native String[] nativeRoute(String from, String to);

    public static native String[] nativeTokens();

    /** Pools as "id|ETH/USDC". */
    public static native String[] nativePools();

    /** Speed test rows: label|structureMs|naiveMs */
    public static native String[] nativeBenchmark(int n);

    /** Optional: use data fetched in Java instead of the simulator. Returns false if a row is invalid. */
    public static native boolean nativeUseLiveFeed(String[] rows);

    public static native String nativeFeedName();
}
