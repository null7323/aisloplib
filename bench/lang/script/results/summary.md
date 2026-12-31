| 用例 | ASL 一般 | ASL 优化 | JavaScript | Python | Lua | C# |
|---|---:|---:|---:|---:|---:|---:|
| `for_sum` | 1.486 ms | 0.051 ms | 0.047 ms | 3.960 ms | 0.300 ms | 0.037 ms |
| `while_sum` | 1.654 ms | 0.054 ms | 0.048 ms | 6.226 ms | 0.800 ms | 0.034 ms |
| `fib_rec` | 0.804 ms | 0.109 ms | 0.053 ms | 1.315 ms | 0.333 ms | 0.027 ms |
| `nested_loop` | 2.325 ms | 0.054 ms | 0.037 ms | 3.981 ms | 0.367 ms | 0.040 ms |
| `closure_counter` | 4.021 ms | 0.210 ms | 0.163 ms | 7.883 ms | 1.800 ms | 0.045 ms |
| `switch_dispatch` | 2.952 ms | 0.150 ms | 0.063 ms | 9.840 ms | 1.067 ms | 0.064 ms |
| `array_update` | 3.963 ms | 0.082 ms | 0.078 ms | 8.730 ms | 1.067 ms | 0.053 ms |
| `object_update` | 1.899 ms | 0.058 ms | 0.033 ms | 7.300 ms | 0.833 ms | 0.032 ms |
| `string_concat` | 0.141 ms | 0.002 ms | 0.025 ms | 0.684 ms | 1.583 ms | 3.060 ms |

相对 ASL 优化的倍率（越大越慢）：

| 用例 | ASL 优化 | JavaScript | Python | Lua | C# |
|---|---:|---:|---:|---:|---:|
| `for_sum` | 1.00x | 0.91x | 77.04x | 5.84x | 0.71x |
| `while_sum` | 1.00x | 0.89x | 115.72x | 14.87x | 0.63x |
| `fib_rec` | 1.00x | 0.49x | 12.10x | 3.07x | 0.25x |
| `nested_loop` | 1.00x | 0.68x | 73.04x | 6.73x | 0.74x |
| `closure_counter` | 1.00x | 0.77x | 37.45x | 8.55x | 0.22x |
| `switch_dispatch` | 1.00x | 0.42x | 65.78x | 7.13x | 0.43x |
| `array_update` | 1.00x | 0.96x | 106.85x | 13.06x | 0.65x |
| `object_update` | 1.00x | 0.57x | 125.22x | 14.29x | 0.54x |
| `string_concat` | 1.00x | 16.33x | 455.87x | 1055.53x | 2040.07x |
