| 用例 | ASL 一般 | ASL 优化 | JavaScript | Python | Lua | C# |
|---|---:|---:|---:|---:|---:|---:|
| `for_sum` | 1.597 ms | 0.079 ms | 0.055 ms | 4.099 ms | 0.333 ms | 0.037 ms |
| `while_sum` | 1.724 ms | 0.064 ms | 0.056 ms | 6.383 ms | 0.867 ms | 0.036 ms |
| `fib_rec` | 0.842 ms | 0.111 ms | 0.055 ms | 1.475 ms | 0.333 ms | 0.029 ms |
| `nested_loop` | 2.534 ms | 0.058 ms | 0.040 ms | 4.234 ms | 0.367 ms | 0.041 ms |
| `closure_counter` | 4.862 ms | 0.213 ms | 0.164 ms | 7.893 ms | 2.000 ms | 0.048 ms |
| `switch_dispatch` | 3.067 ms | 0.154 ms | 0.066 ms | 10.131 ms | 1.100 ms | 0.077 ms |
| `array_update` | 3.924 ms | 0.477 ms | 0.083 ms | 9.370 ms | 1.167 ms | 0.066 ms |
| `object_update` | 1.795 ms | 0.196 ms | 0.029 ms | 7.965 ms | 0.867 ms | 0.033 ms |
| `string_concat` | 0.129 ms | 0.134 ms | 0.039 ms | 0.709 ms | 1.600 ms | 3.150 ms |

相对 ASL 优化的倍率（越大越慢）：

| 用例 | ASL 优化 | JavaScript | Python | Lua | C# |
|---|---:|---:|---:|---:|---:|
| `for_sum` | 1.00x | 0.70x | 52.22x | 4.25x | 0.47x |
| `while_sum` | 1.00x | 0.86x | 99.11x | 13.46x | 0.55x |
| `fib_rec` | 1.00x | 0.50x | 13.27x | 3.00x | 0.26x |
| `nested_loop` | 1.00x | 0.68x | 72.74x | 6.30x | 0.71x |
| `closure_counter` | 1.00x | 0.77x | 37.11x | 9.40x | 0.23x |
| `switch_dispatch` | 1.00x | 0.43x | 65.70x | 7.13x | 0.50x |
| `array_update` | 1.00x | 0.17x | 19.65x | 2.45x | 0.14x |
| `object_update` | 1.00x | 0.15x | 40.60x | 4.42x | 0.17x |
| `string_concat` | 1.00x | 0.29x | 5.28x | 11.91x | 23.46x |
