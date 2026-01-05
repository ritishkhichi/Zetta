

# TPCH Query 5 – C++ Multithreaded Implementation

This project implements **TPC-H Query 5** in C++ with support for **single-threaded and multi-threaded execution**. The program processes **Scale Factor 2 (SF2)** TPCH data and computes total revenue by nation for orders placed in **1994** within the **ASIA** region.

## Features

* Fully implemented Query 5 logic
* Efficient data loading with **early filtering**
* **Multithreading support** (configurable thread count)
* Fast parsing and optimized data structures
* Outputs revenue by nation sorted in descending order

## Key Results (SF2)

| Threads | Time   | Correct Output  |
| ------: | ------ | --------------- |
|       1 | ~16.9s | Yes             |
|       4 | ~15.0s | Yes (identical) |

Top Nations:

```
INDONESIA
CHINA
INDIA
JAPAN
VIETNAM
```

## Why Multithreading Speedup Is Modest

Most time is spent loading data (not parallelized), and aggressive filtering reduces work to ~73K lineitems—so threading overhead limits gains.

## How To Run

1. Generate TPCH data at **SF2**
2. Build using CMake
3. Run with parameters such as:

```
--r_name ASIA
--start_date 1994-01-01
--end_date 1995-01-01
--threads <N>
--table_path <tpch_data_path>
--result_path <output_file>
```

## Output

Revenue per nation (descending), written to the specified result file.

## Status

✔ All required functions implemented
✔ Correct SF2 results
✔ Stable & optimized

---
