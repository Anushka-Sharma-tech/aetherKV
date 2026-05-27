# 🌌 AetherKV — High-Performance Persistent In-Memory Key-Value Store

AetherKV is a lightweight, ultra-fast, in-memory key-value storage engine built from scratch in C++17. Inspired by Redis, it combines sub-microsecond volatile RAM caching with sequential disk serialization persistence and dynamic Time-To-Live (TTL) state management.

---

## 🏷️ Why "AetherKV"?
In classical physics, the **Aether** represents the weightless, invisible medium that fills the upper regions of space. This project mirrors those exact qualities: data entries reside fluidly within volatile system RAM for instantaneous execution, while transient keys smoothly evaporate out of memory the exact millisecond their lifetime thresholds expire.

---

## ⚡ Core Engine Features
* **Primitive Operations:** `SET`, `GET`, and `DEL` scale at $O(1)$ constant time complexity.
* **Temporal Controls:** `TTL` initialization (seconds precision) and `TTLCHECK` remaining-lifetime delta calculations.
* **State Introspection:** `KEYS` enumeration, `COUNT` mapping evaluation, and a global database `FLUSH`.
* **Durability Layer:** Manual and automatic structural snapshot serialization to a persistent physical storage block (`store.db`).
* **Multi-Word Tokenization:** Natively handles string values containing whitespace boundaries (e.g., `SET location New Delhi`).

---

## 🏗️ System Architecture & Mechanics

### 1. Dual-Map Memory Layout

The storage subsystem maintains two parallel, unordered hash configurations inside the process address space:

* `store`: Maps string keys directly to string value references (O(1) average lookup complexity).
* `expiryMap`: Maps string keys to absolute 64-bit UNIX epoch expiration timestamps (`long long`).

---

### 2. Lazy Expiration (Passive Eviction)

To maximize throughput and eliminate the CPU overhead of asynchronous cleanup threads, AetherKV utilizes **Lazy Expiration**. Key eviction is deferred until the entry is explicitly accessed by a query (`GET`, `TTLCHECK`, `KEYS`, etc.).

When touched, the engine checks whether the current UNIX timestamp exceeds the expiration boundary. If true, the stale entry is instantly removed from both memory structures and `(nil)` is returned.

```text
   [ Client Query ]
          │
          ▼

┌──────────────────────┐
│ Check expiryMap[key] │
└──────────┬───────────┘
           │
     Is key expired?
           │
├── YES ──► [ Erase from store & expiryMap ] ───► Return (nil)
│
└── NO ───► [ Read value from store ] ─────────► Return Value
```

---

### 3. Stateful Transaction Persistence Format

AetherKV writes data into an isolated, human-readable snapshot database file (`store.db`). Records are separated using three-dash delimiters (`---`), enabling straightforward debugging using standard text editors while allowing rapid database restoration during engine startup.

---

## 📊 Structural Engine Comparison to Production Systems

| Architecture Vector | 🌌 AetherKV Engine | 🔴 Redis Infrastructure |
| :--- | :--- | :--- |
| **Primary Data Frame** | `std::unordered_map` (Hash Table) | Custom hash dictionary (`dict.c`) |
| **Eviction Mechanics** | Passive Lazy Expiration | Lazy + Active randomized expiration |
| **Persistence Boundary** | Plain text snapshot serialization | RDB / AOF persistence |
| **Execution Topology** | Single-threaded REPL | Event-driven single-threaded core |
| **Transport Layer** | Local terminal interface | TCP socket networking with RESP |

---

### 4. Command Execution Pipeline

Each user command is parsed through a lightweight REPL execution loop:

1. Read user input from terminal
2. Tokenize command arguments
3. Validate syntax and parameters
4. Execute operation against in-memory structures
5. Return formatted response output

Supported commands include:

* `SET`
* `GET`
* `DEL`
* `TTL`
* `TTLCHECK`
* `COUNT`
* `KEYS`
* `SAVE`
* `LOAD`
* `FLUSH`
* `BENCH`

---

### 5. Persistence Lifecycle

The persistence subsystem ensures data durability across engine restarts:

* `SAVE` serializes current RAM state into `store.db`
* `LOAD` reconstructs in-memory maps from disk snapshots
* Expired keys are skipped during reload
* Database restoration occurs automatically at engine startup

---

### 6. Benchmarking Layer

AetherKV includes a built-in benchmark engine to measure insertion throughput performance under heavy write workloads.

Example benchmark session:

```text
aetherKV> BENCH
Inserted 100000 keys in 45ms
```

This validates:

* Constant-time hash insertions
* Efficient allocator behavior
* Minimal persistence overhead
* High-speed in-memory execution characteristics

---

### 7. Future System Expansion Possibilities

Potential production-grade extensions include:

* RESP protocol compatibility
* TCP socket networking
* Multi-threaded execution pools
* LRU/LFU eviction algorithms
* Binary snapshot compression
* Publish/Subscribe messaging
* Append-Only File journaling
* Distributed replication clusters
* Sharded partition architectures
