| 用例 | ASL 一般 | ASL 优化 | JavaScript | Python | Lua | C# |
|---|---:|---:|---:|---:|---:|---:|
| `for_sum` | 2.143 ms | 0.107 ms | 0.066 ms | 5.264 ms | 0.467 ms | 0.056 ms |
| `while_sum` | 2.050 ms | 0.128 ms | 0.066 ms | 8.512 ms | 1.067 ms | 0.054 ms |
| `fib_rec` | 1.165 ms | 0.152 ms | 0.091 ms | 1.801 ms | 0.567 ms | 0.033 ms |
| `nested_loop` | 3.096 ms | 0.119 ms | 0.047 ms | 5.522 ms | 0.667 ms | 0.061 ms |
| `closure_counter` | 6.905 ms | 6.663 ms | 0.239 ms | 10.466 ms | 2.667 ms | 0.086 ms |
| `switch_dispatch` | 3.930 ms | 0.289 ms | 0.144 ms | 13.375 ms | 1.733 ms | 0.146 ms |
| `array_update` | 5.505 ms | 0.492 ms | 0.135 ms | 13.044 ms | 1.867 ms | 0.113 ms |
| `object_update` | 2.520 ms | 0.301 ms | 0.047 ms | 9.790 ms | 1.267 ms | 0.108 ms |
| `string_concat` | 0.218 ms | 0.220 ms | 0.093 ms | 1.206 ms | 3.283 ms | 11.624 ms |

相对 ASL 优化的倍率（越大越慢）：

| 用例 | ASL 优化 | JavaScript | Python | Lua | C# |
|---|---:|---:|---:|---:|---:|
| `for_sum` | 1.00x | 0.61x | 49.06x | 4.35x | 0.52x |
| `while_sum` | 1.00x | 0.52x | 66.76x | 8.37x | 0.43x |
| `fib_rec` | 1.00x | 0.60x | 11.86x | 3.73x | 0.22x |
| `nested_loop` | 1.00x | 0.39x | 46.21x | 5.58x | 0.51x |
| `closure_counter` | 1.00x | 0.04x | 1.57x | 0.40x | 0.01x |
| `switch_dispatch` | 1.00x | 0.50x | 46.22x | 5.99x | 0.51x |
| `array_update` | 1.00x | 0.27x | 26.49x | 3.79x | 0.23x |
| `object_update` | 1.00x | 0.16x | 32.51x | 4.21x | 0.36x |
| `string_concat` | 1.00x | 0.43x | 5.49x | 14.94x | 52.89x |
