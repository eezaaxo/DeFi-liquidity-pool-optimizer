<<<<<<< HEAD
# DeFi Liquidity Pool Optimizer

Data Structure and Algorithm project, University of Mianwali.

**Student:** Momeeza Naumani (BCS-F25-E23)  **Teacher:** Sir Shahzeb Iqbal

A Java Swing application with a C++ engine, joined by JNI. It ranks automated market maker (AMM) liquidity pools by risk-adjusted yield, answers time-window questions and finds swap routes. The core of the project is three data structures written from scratch in C++:

| Structure | Used for | Time |
|---|---|---|
| Segment tree (`segment_tree.h`) | total fees, volume and price high/low for any time window | query and update O(log n) |
| Indexed heap (`heap.h`) | strategies ranked by score, only the changed one is moved | best O(1), update O(log n) |
| Token graph (`graph.h`) | fewest-swap route (BFS) and lowest-fee route (Dijkstra) | O(V + E), O((V + E) log V) |

> Educational project. The data is simulated and nothing here is financial advice.

## Screenshots

Add your own screenshots to `docs/screenshots/` and link them here after you run the program.

## Folder structure

```
defi-pool-optimizer/
├── README.md
├── .gitignore
├── build.sh / build.bat      build the C++ library and the Java classes
├── run.sh / run.bat          start the program
├── test.sh / test.bat        run all tests
├── backend/                  C++ part
│   ├── segment_tree.h        segment tree (sum, min, max)
│   ├── heap.h                StrategyHeap (indexed max-heap)
│   ├── graph.h               TokenGraph, BFS, Dijkstra, MinHeap
│   ├── data_feed.h           DataFeed, SimulatedFeed, LiveApiFeed
│   ├── pool.h                Pool (four segment trees per pool)
│   ├── engine.h / engine.cpp OptimizerEngine (scoring, ranking, benchmark)
│   ├── jni_bridge.cpp        JNI functions called from Java
│   └── tests/                C++ tests
├── frontend/                 Java part
│   ├── src/defi/             Main, GUIController, NativeBridge, chart panels
│   └── test/defi/            BridgeSmokeTest (tests Java <-> C++)
└── docs/                     proposal PDF and screenshots
```

## How to build and run

You need a **JDK 11 or newer** and a **C++17 compiler (g++)**.

**Linux / macOS**
```
./build.sh
./run.sh
```
(Linux: `sudo apt install g++ openjdk-21-jdk`. macOS: install Xcode command line tools and a JDK.)

**Windows**
1. Install a 64-bit JDK and 64-bit MinGW-w64 (g++). Both must be 64-bit.
2. Set `JAVA_HOME` to the JDK folder, for example `C:\Program Files\Java\jdk-21`.
3. In a terminal inside the project folder:
```
build.bat
run.bat
```

If the window says the C++ library could not be loaded, run the build script first.

## How to use the program

- **Ranking:** choose a risk profile (Conservative, Balanced, Aggressive) and click Refresh. Each refresh adds one simulated hour of data. Tick "Auto-refresh" to watch the ranking change.
- **Window query:** choose a pool and a number of hours. The segment tree returns total fees, total volume and the highest and lowest price, and the chart shows the values.
- **Routes:** choose two tokens. You get the route with the fewest swaps (BFS) and the route with the lowest total fee (Dijkstra). Try WBTC to USDC: the direct pool has 1 swap but a 1 % fee, the cheaper route goes through ETH.
- **Performance:** runs the speed test of the data structures against simple loops and full re-sorting.

## How the score is calculated

```
APR        = (fees of the last 24 hours / total value locked) x 365
volatility = (highest price - lowest price) / lowest price     over the last 24 hours
score      = APR - riskFactor x volatility
```

Risk factor: Conservative 30, Balanced 10, Aggressive 1. A higher factor punishes price swings more, so stable pools win for conservative users.

## How the parts work together

```
Java GUI (GUIController) -> NativeBridge (JNI) -> OptimizerEngine (C++)
   OptimizerEngine -> DataFeed -> Pool (segment trees) -> score -> StrategyHeap
                                                      -> TokenGraph (routes)
```

Java only shows data and reads clicks. The C++ side owns all data structures and returns rows as strings with `|` separators (see the top of `backend/jni_bridge.cpp`).

## Tests

```
./test.sh        (Windows: test.bat)
```

| Test | What it checks |
|---|---|
| `test_segment_tree` | 3,000 random queries and updates against a brute-force loop |
| `test_heap` | random insert, update and extract against a sorted reference |
| `test_graph` | BFS and Dijkstra against answers worked out by hand |
| `test_engine` | ranking, window queries, routes, live feed, benchmark |
| `BridgeSmokeTest` | Java receives correct answers through JNI |

## Proposal requirements and where they are done

| Requirement from the proposal | Where |
|---|---|
| Segment tree with range query and point update | `backend/segment_tree.h`, `backend/pool.h` |
| Indexed heap, best in O(1), update-key in O(log n) | `backend/heap.h` |
| Token graph, fewest-swap and lowest-fee routes | `backend/graph.h` |
| Data feed with simulator, optional live data | `backend/data_feed.h`, `nativeUseLiveFeed` in the JNI bridge |
| Risk-adjusted scoring, three risk profiles | `backend/engine.cpp` |
| Java Swing GUI linked to C++ through JNI | `frontend/src/defi/`, `backend/jni_bridge.cpp` |
| Window statistics for a pool | Window query tab |
| Best route between two tokens | Routes tab |
| Speed comparison with naive methods | Performance tab, `OptimizerEngine::benchmark` |
| Tests against brute force and by hand | `backend/tests/`, `frontend/test/` |

## Limitations

- Only constant-product pools are modelled.
- The score is a heuristic and does not predict returns.
- The route fee is the sum of pool fees; the price impact of the trade size is not modelled.
- `LiveApiFeed` is ready to receive rows (`poolId|tokenA|tokenB|feeTier|price|volume|fees|tvl`), but the code that fetches a real public API in Java is future work.

## Future work

Arbitrage detection with Bellman-Ford, impermanent-loss estimation in the score, fetching real API data in Java, and support for concentrated-liquidity pools.
=======
# DeFi-liquidity-pool-optimizer
>>>>>>> 1cc83dab92948a7d4f00c37f6e8232590af56015
