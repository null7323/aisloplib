| 用例 | ASL 一般 | ASL 优化 | JavaScript | Python | Lua | C# |
|---|---:|---:|---:|---:|---:|---:|
| `for_sum` | 2.171 ms | 0.102 ms | 0.067 ms | 4.663 ms | 0.467 ms | 0.061 ms |
| `while_sum` | 2.133 ms | 0.106 ms | 0.066 ms | 8.062 ms | 0.967 ms | 0.056 ms |
| `fib_rec` | 1.125 ms | 0.153 ms | 0.091 ms | 1.958 ms | 0.467 ms | 0.038 ms |
| `nested_loop` | 3.055 ms | 0.132 ms | 0.047 ms | 5.335 ms | 0.733 ms | 0.070 ms |
| `closure_counter` | 6.192 ms | 0.298 ms | 0.233 ms | 9.868 ms | 2.667 ms | 0.106 ms |
| `switch_dispatch` | 4.038 ms | 0.260 ms | 0.141 ms | 12.562 ms | 1.700 ms | 0.262 ms |
| `array_update` | 5.257 ms | 0.149 ms | 0.123 ms | 12.381 ms | 1.967 ms | 0.111 ms |
| `object_update` | 2.315 ms | 0.301 ms | 0.044 ms | 9.812 ms | 1.233 ms | 0.047 ms |
| `string_concat` | 0.180 ms | 0.191 ms | 0.038 ms | 1.236 ms | 3.633 ms | 10.580 ms |

相对 ASL 优化的倍率（越大越慢）：

| 用例 | ASL 优化 | JavaScript | Python | Lua | C# |
|---|---:|---:|---:|---:|---:|
| `for_sum` | 1.00x | 0.66x | 45.63x | 4.57x | 0.59x |
| `while_sum` | 1.00x | 0.62x | 76.20x | 9.14x | 0.53x |
| `fib_rec` | 1.00x | 0.60x | 12.82x | 3.06x | 0.25x |
| `nested_loop` | 1.00x | 0.36x | 40.57x | 5.58x | 0.53x |
| `closure_counter` | 1.00x | 0.78x | 33.15x | 8.96x | 0.35x |
| `switch_dispatch` | 1.00x | 0.54x | 48.41x | 6.55x | 1.01x |
| `array_update` | 1.00x | 0.83x | 83.32x | 13.23x | 0.75x |
| `object_update` | 1.00x | 0.15x | 32.54x | 4.09x | 0.16x |
| `string_concat` | 1.00x | 0.20x | 6.48x | 19.05x | 55.48x |
