# Mixed-format native C ABI concurrency regression

The C ABI permits concurrent calls on **different contexts**, each exclusively
owned by its worker for the duration of a call. Enter the Blood runtime on
each foreign host thread using `blood_thread_enter()`, destroy the thread's
contexts before leaving, and call `blood_thread_leave()` on that thread.
Keep borrowed input immutable and maintain disjoint, aligned output storage.
A context and its file handles are not concurrently reentrant; serialize
access or allocate a separate context. This test deliberately does not invoke
unsupported same-context concurrent calls.

`tests/c/test_mixed_context_threads.cpp` uses eight host threads and twenty
synchronized rounds. Each thread rotates through all ten synthetic cases
twice, with its own unlimited context, 64 MiB finite context (threads=1),
and 1-byte limit context:

- CR2 reduced 4:2:2 and 4:2:0 full native sample groups.
- CR2 indexed two-plane primary and secondary, with separate ordinary mosaic
  primary decode.
- Explicit headerless CHDK 10- and 12-bit packed input, padded output rows.
- Deflate tiled DNG native binary32 bits (including signed zero, nonfinite
  payloads and subnormal values).
- Two-track CR3 secondary and ordinary primary mosaic.

The test uses the existing independently encoded synthetic fixture builders,
extracted into test-only headers, and independent expected sample values.
Each successful call checks every native word, shape and caller guards.
Invalid layout/index/capacity and deliberately insufficient memory are tested
before a valid reuse; error state in a different context must remain
unchanged. Trap state must be zero. Inputs are shared read-only; all outputs
and contexts are worker-local. All cases run in both memory modes.

Linux release C ABI evidence: runtime source `d9fd44cba279a64be294392ef3bb6a1ec564149b`,
shared-library SHA-256
`74e494cafb4a55c685163325397eddc1dd2933e7005ec43d7202a733200cc967`;
Blood 0.0.28, Clang 19.1.7. The script builds the test under the existing C++17
consumer toolchain. Windows CI wiring uses the existing MSVC compiler path;
native Windows/macOS results are not claimed until those CI runners execute it.

This is a **correctness** and context-isolation test, not a throughput or
scaling benchmark. The fixtures are synthetic, not additional camera support
evidence. The finite path uses serial scratch limits; general internal worker
pool size remains process-wide (`BLOOD_THREADS`) in the pinned runtime. It
does not verify every ABI operation or imply every format is internally
parallel.

Observed Linux result: three fresh processes each at `BLOOD_THREADS=1,2,4,8`
(12 runs, 1,920/1,920 exact mixed cases), plus one successful invocation
through `sh scripts/test_cr2_c.sh` (160/160). Existing CR2 indexed/reduced,
threaded, restart and legacy TIF consumers passed. The extracted CR3 and
float-DNG fixture consumers also passed independently; native-float DNG
covered 12 synthetic layouts and 6,384 truncations/mutations.
