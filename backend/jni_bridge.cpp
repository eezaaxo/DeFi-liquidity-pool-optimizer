// jni_bridge.cpp
// JNI functions for the Java class defi.NativeBridge.
// The C++ side owns the engine; Java only receives strings and numbers.
// Row formats (fields are separated by '|'):
//   ranking : rank|poolId|pair|score|apr|volatility|tvl|feeTier
//   window  : buckets|fees|volume|high|low
//   route   : tokenA>tokenB>...|hops|totalFee      (or "none")
//   bench   : label|structureMs|naiveMs
#include <jni.h>
#include <cstdarg>
#include <cstdio>
#include <stdexcept>
#include <memory>
#include <string>
#include <vector>
#include "engine.h"

namespace {

std::unique_ptr<OptimizerEngine> g_engine;

void throwJava(JNIEnv* env, const std::string& msg) {
    jclass ex = env->FindClass("java/lang/RuntimeException");
    if (ex) env->ThrowNew(ex, msg.c_str());
}

OptimizerEngine& engine(JNIEnv*) {
    if (!g_engine) throw std::runtime_error("engine not initialised: call nativeInit() first");
    return *g_engine;
}

std::string fmt(const char* f, ...) {
    char buf[512];
    va_list ap;
    va_start(ap, f);
    vsnprintf(buf, sizeof(buf), f, ap);
    va_end(ap);
    return buf;
}

jobjectArray toJavaArray(JNIEnv* env, const std::vector<std::string>& v) {
    jclass strCls = env->FindClass("java/lang/String");
    jobjectArray arr = env->NewObjectArray(static_cast<jsize>(v.size()), strCls, nullptr);
    for (std::size_t i = 0; i < v.size(); i++) {
        jstring s = env->NewStringUTF(v[i].c_str());
        env->SetObjectArrayElement(arr, static_cast<jsize>(i), s);
        env->DeleteLocalRef(s);
    }
    return arr;
}

std::string fromJava(JNIEnv* env, jstring js) {
    const char* c = env->GetStringUTFChars(js, nullptr);
    std::string s(c ? c : "");
    if (c) env->ReleaseStringUTFChars(js, c);
    return s;
}

std::string routeToString(const Route& r) {
    if (!r.found) return "none";
    std::string path;
    for (std::size_t i = 0; i < r.path.size(); i++) { if (i) path += ">"; path += r.path[i]; }
    return fmt("%s|%d|%.6f", path.c_str(), r.hops, r.totalFee);
}

} // namespace

extern "C" {

JNIEXPORT void JNICALL Java_defi_NativeBridge_nativeInit(JNIEnv* env, jclass) {
    try { g_engine.reset(new OptimizerEngine(std::unique_ptr<DataFeed>(new SimulatedFeed()))); }
    catch (const std::exception& e) { throwJava(env, e.what()); }
}

JNIEXPORT jobjectArray JNICALL Java_defi_NativeBridge_nativeRefresh(JNIEnv* env, jclass, jint k, jint profile) {
    try {
        OptimizerEngine& e = engine(env);
        int p = profile < 0 ? 0 : (profile > 2 ? 2 : profile);
        std::vector<std::string> rows;
        for (const RankedStrategy& r : e.refresh(k, static_cast<RiskProfile>(p))) {
            rows.push_back(fmt("%d|%d|%s|%.6f|%.6f|%.6f|%.2f|%.6f", r.rank, r.poolId, r.pair.c_str(),
                               r.score, r.apr, r.volatility, r.tvl, r.feeTier));
        }
        return toJavaArray(env, rows);
    } catch (const std::exception& ex) { throwJava(env, ex.what()); return nullptr; }
}

JNIEXPORT jstring JNICALL Java_defi_NativeBridge_nativeQueryWindow(JNIEnv* env, jclass, jint poolId, jint lastK) {
    try {
        OptimizerEngine& e = engine(env);
        WindowStats w = e.queryWindow(poolId, lastK);
        return env->NewStringUTF(fmt("%d|%.6f|%.6f|%.6f|%.6f", w.buckets, w.fees, w.volume, w.high, w.low).c_str());
    } catch (const std::exception& ex) { throwJava(env, ex.what()); return nullptr; }
}

JNIEXPORT jdoubleArray JNICALL Java_defi_NativeBridge_nativeSeries(JNIEnv* env, jclass, jint poolId, jint lastK, jint metric) {
    try {
        OptimizerEngine& e = engine(env);
        std::vector<double> v = e.series(poolId, lastK, metric);
        jdoubleArray arr = env->NewDoubleArray(static_cast<jsize>(v.size()));
        if (!v.empty()) env->SetDoubleArrayRegion(arr, 0, static_cast<jsize>(v.size()), v.data());
        return arr;
    } catch (const std::exception& ex) { throwJava(env, ex.what()); return nullptr; }
}

JNIEXPORT jobjectArray JNICALL Java_defi_NativeBridge_nativeRoute(JNIEnv* env, jclass, jstring from, jstring to) {
    try {
        OptimizerEngine& e = engine(env);
        RoutePair rp = e.bestRoute(fromJava(env, from), fromJava(env, to));
        return toJavaArray(env, {routeToString(rp.fewest), routeToString(rp.cheapest)});
    } catch (const std::exception& ex) { throwJava(env, ex.what()); return nullptr; }
}

JNIEXPORT jobjectArray JNICALL Java_defi_NativeBridge_nativeTokens(JNIEnv* env, jclass) {
    try {
        OptimizerEngine& e = engine(env);
        return toJavaArray(env, e.tokens());
    } catch (const std::exception& ex) { throwJava(env, ex.what()); return nullptr; }
}

JNIEXPORT jobjectArray JNICALL Java_defi_NativeBridge_nativePools(JNIEnv* env, jclass) {
    try {
        OptimizerEngine& e = engine(env);
        std::vector<std::string> rows;
        for (const auto& p : e.pools()) rows.push_back(fmt("%d|%s", p.first, p.second.c_str()));
        return toJavaArray(env, rows);
    } catch (const std::exception& ex) { throwJava(env, ex.what()); return nullptr; }
}

JNIEXPORT jobjectArray JNICALL Java_defi_NativeBridge_nativeBenchmark(JNIEnv* env, jclass, jint n) {
    try {
        std::vector<std::string> rows;
        for (const BenchRow& b : OptimizerEngine::benchmark(n))
            rows.push_back(fmt("%s|%.4f|%.4f", b.label.c_str(), b.structureMs, b.naiveMs));
        return toJavaArray(env, rows);
    } catch (const std::exception& ex) { throwJava(env, ex.what()); return nullptr; }
}

// Optional: replace the simulator by data fetched in Java (rows: see parseSnapshotRow).
JNIEXPORT jboolean JNICALL Java_defi_NativeBridge_nativeUseLiveFeed(JNIEnv* env, jclass, jobjectArray rows) {
    try {
        OptimizerEngine& e = engine(env);
        std::vector<PoolSnapshot> snaps;
        jsize n = env->GetArrayLength(rows);
        for (jsize i = 0; i < n; i++) {
            jstring js = static_cast<jstring>(env->GetObjectArrayElement(rows, i));
            PoolSnapshot s;
            bool ok = parseSnapshotRow(fromJava(env, js), s);
            env->DeleteLocalRef(js);
            if (!ok) return JNI_FALSE;
            snaps.push_back(s);
        }
        std::unique_ptr<LiveApiFeed> live(new LiveApiFeed());
        live->setSnapshots(snaps);
        e.setFeed(std::move(live));
        return JNI_TRUE;
    } catch (const std::exception& ex) { throwJava(env, ex.what()); return JNI_FALSE; }
}

JNIEXPORT jstring JNICALL Java_defi_NativeBridge_nativeFeedName(JNIEnv* env, jclass) {
    try {
        OptimizerEngine& e = engine(env);
        return env->NewStringUTF(e.feedName().c_str());
    } catch (const std::exception& ex) { throwJava(env, ex.what()); return nullptr; }
}

} // extern "C"
