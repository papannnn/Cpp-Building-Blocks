# C++ Building Blocks

Rebuilding core C++ components from scratch (smart pointers, containers, allocators, thread pools, lock-free queues) to prepare for C++ interviews.

Each block is implemented, tested, and compared with its standard or well-known equivalent.

## How the ranking works

- **Difficulty (D)**, 1 to 5: how hard it is to get *correct*, not just compiling.
- **Learning (L)**, 1 to 5: how much finishing it teaches you, weighted towards what interviews ask about.

Blocks are sorted by difficulty, then by learning value within each level. The scores are judgement calls, so adjust them as you go.

## Short on time? Do these eight first

| Order | Block | D | L | Interview topics it covers |
|:-:|---|:-:|:-:|---|
| 1 | `unique_ptr` | 1 | 4 | RAII, ownership, move semantics |
| 2 | `vector` | 2 | 5 | Object lifetime, exception safety, iterator invalidation |
| 3 | Blocking queue | 2 | 4 | Mutexes, condition variables, shutdown |
| 4 | `shared_ptr` / `weak_ptr` | 3 | 5 | Control blocks, atomic reference counts |
| 5 | Hash map | 3 | 4 | Hashing, probing, cache locality |
| 6 | Thread pool | 3 | 4 | Task lifetime, futures, clean shutdown |
| 7 | Pool allocator | 3 | 4 | Alignment, free lists, fragmentation |
| 8 | SPSC queue | 3 | 5 | Memory ordering, false sharing |

## Checklist

Tick a block only when it meets the [definition of done](#definition-of-done).

### Difficulty 1: warm-up

- [ ] **1. `unique_ptr`** (L4): RAII, move-only types, custom deleters, empty base optimization.
  - *Test:* deleter runs exactly once, self-move, `reset`, `sizeof` equals a raw pointer.
- [ ] **2. Ring buffer, single-threaded** (L3): index wrapping, full vs. empty, power-of-two masking. The base for the SPSC queue.
  - *Test:* wraparound, full and empty edges, capacity of 1.
- [ ] **3. `array`** (L2): aggregates, `constexpr`, iterators.
  - *Test:* `static_assert` checks, zero size, range-`for`.
- [ ] **4. `lock_guard` / `unique_lock`** (L2): scoped locking, deferred and transferred ownership.
  - *Test:* unlocks when an exception is thrown, moved-from lock does nothing.

### Difficulty 2: core

- [ ] **5. `vector`** (L5): raw storage, placement `new`, growth, rule of five, strong exception guarantee, `move_if_noexcept`.
  - *Test:* throwing copy during growth, move-only elements, `v.push_back(v[0])` while reallocating.
- [ ] **6. Arena (bump) allocator** (L4): alignment arithmetic, bulk free, `std::pmr::memory_resource`.
  - *Test:* alignment of every allocation, exhaustion, reset and reuse.
- [ ] **7. LRU cache** (L4): hash map plus linked list, O(1) `get` and `put`. A classic live-coding question.
  - *Test:* eviction order, updating an existing key, capacity of 1.
- [ ] **8. Bounded blocking queue** (L4): `mutex`, `condition_variable`, spurious wakeups, closing.
  - *Test:* many producers and consumers, nothing lost or duplicated, `close()` wakes every waiter.
- [ ] **9. `optional`** (L3): manual lifetime in aligned storage, conditionally trivial members.
  - *Test:* construct and destroy counts, assignment across all empty/full combinations.
- [ ] **10. `span` / `string_view`** (L2): non-owning views, dangling, passing by value.
  - *Test:* empty views, subviews, `constexpr` use.

### Difficulty 3: interview favourites

- [ ] **11. SPSC lock-free queue** (L5): acquire/release, false sharing, cached indices. Start with block 2.
  - *Test:* millions of items arrive in order, TSan clean, benchmark against block 8.
- [ ] **12. `shared_ptr` / `weak_ptr`** (L5): control block, atomic counts, `make_shared`, aliasing, type-erased deleters.
  - *Test:* cycles broken by `weak_ptr`, `lock()` racing the last release, copies across threads.
- [ ] **13. Thread pool** (L4): worker loop, `packaged_task` and `future`, exceptions in tasks, shutdown. Uses block 8.
  - *Test:* all tasks run, exceptions reach the future, destruction with tasks still queued.
- [ ] **14. Hash map, open addressing** (L4): linear or Robin Hood probing, load factor, tombstones, cache behaviour.
  - *Test:* random operations checked against `std::unordered_map`, a hash where everything collides.
- [ ] **15. Pool (free-list) allocator** (L4): fixed-size blocks, intrusive free list, O(1) allocation.
  - *Test:* block reuse, exhaustion, alignment, benchmark against `new`/`delete`.
- [ ] **16. `function`** (L4): type erasure, small buffer optimization, hand-written vtables.
  - *Test:* small and large callables, copy and move, calling when empty.
- [ ] **17. `string` with SSO** (L3): small string optimization, null termination, growth.
  - *Test:* lengths either side of the SSO limit, self-append, embedded `\0`.
- [ ] **18. Intrusive linked list** (L3): node ownership, O(1) unlink, no allocation per insert.
  - *Test:* removal at head, middle and tail, removal while iterating.

### Difficulty 4: advanced

- [ ] **19. General-purpose `malloc`** (L5): size classes, splitting and coalescing, `mmap`, fragmentation.
  - *Test:* random allocate/free with fill patterns to catch overlap, alignment, coalescing.
- [ ] **20. Spinlock and seqlock** (L4): test-and-test-and-set, backoff, optimistic reads, fences.
  - *Test:* readers never see a torn value. Store the payload as atomics to avoid a formal data race.
- [ ] **21. Bounded MPMC queue** (L4): compare-and-swap loops, per-slot sequence numbers (Vyukov's design).
  - *Test:* many producers and consumers, every item seen exactly once, TSan clean.
- [ ] **22. `variant` and `visit`** (L4): variadic templates, aligned storage, dispatch tables.
  - *Test:* right destructor on type change, `valueless_by_exception`, multi-variant `visit`.
- [ ] **23. Limit order book** (L4): combines pools, intrusive lists and hash maps. Best for trading and low-latency roles.
  - *Test:* price-time priority, partial fills, cancels, checked against a simple slow version.
- [ ] **24. `hive` (C++26)** (L3): linked element blocks, skipfields, reusing erased slots, stable pointers. Builds on blocks 15 and 18.
  - *Test:* pointers survive unrelated inserts and erases, iteration skips erased slots, random operations checked against `std::list`, benchmark iteration against `std::list` and `vector`.
- [ ] **25. `map` (red-black tree)** (L2): rotations, rebalancing, stable iterators. Know the theory even if you skip the code.
  - *Test:* tree invariants hold after every random insert and erase.

### Difficulty 5: expert

- [ ] **26. Lock-free stack with hazard pointers** (L5): the ABA problem, safe memory reclamation.
  - *Test:* heavy push/pop under ASan and TSan, all retired nodes eventually freed.
- [ ] **27. Work-stealing deque** (L4): Chase-Lev algorithm, sequential consistency. Can be plugged into block 13.
  - *Test:* owner and thieves racing for the last item, growth while stealing.
- [ ] **28. Coroutine `task<T>`** (L3): promise types, awaiters, symmetric transfer.
  - *Test:* exception propagation, no leaked frames, long chains without stack overflow.

## Definition of done

- [ ] **Written from memory**, using only the interface as a reference. Compare with a real implementation afterwards.
- [ ] **Unit tests** cover normal use, edge cases, and the *Test* line above.
- [ ] **Lifetimes checked** with an element type that counts constructions and destructions (where it owns objects).
- [ ] **ASan and UBSan clean**, plus **TSan clean** for anything concurrent.
- [ ] **Benchmarked** in an optimized build against the standard equivalent (where speed is the point).
- [ ] **Notes written**: design choices, trade-offs, complexity, and what differs from the real one.
- [ ] **Explained out loud** in five minutes without looking at the code, as in an interview.

## Testing

Tests use [GoogleTest](https://github.com/google/googletest) (`sudo apt install libgtest-dev` on Ubuntu). From a block's folder:

```bash
# Memory errors, leaks and undefined behaviour
g++ -std=c++20 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined \
    test.cpp -lgtest -lgtest_main -pthread -o test_asan && ./test_asan

# Data races (cannot be combined with ASan)
g++ -std=c++20 -Wall -Wextra -Wpedantic -g -O1 -fsanitize=thread \
    test.cpp -lgtest -lgtest_main -pthread -o test_tsan && ./test_tsan
```

Passing tests do not prove concurrent code correct. x86 hides many memory-ordering mistakes, and TSan only reports races that occur during the run and does not support `std::atomic_thread_fence`. For every atomic operation, write down why its ordering is sufficient.

## Layout

One folder per block, numbered as in the checklist:

```text
blocks/
└── 01-unique-ptr/
    ├── unique_ptr.hpp   # implementation
    ├── test.cpp         # unit tests
    ├── bench.cpp        # benchmark, where relevant
    └── README.md        # notes and trade-offs
```
