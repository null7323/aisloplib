| 用例 | ASL 一般 | ASL 优化 | JavaScript | Python | Lua | C# |
|---|---:|---:|---:|---:|---:|---:|
| `for_sum` | 3.260 ms | 0.186 ms | 0.108 ms | 5.313 ms | 0.800 ms | 0.133 ms |
| `while_sum` | 4.116 ms | 0.249 ms | 0.109 ms | 7.126 ms | 1.767 ms | 0.121 ms |
| `fib_rec` | 1.707 ms | 1.686 ms | 0.131 ms | 1.534 ms | 0.800 ms | 0.059 ms |
| `nested_loop` | 4.604 ms | 0.163 ms | 0.089 ms | 5.226 ms | 1.067 ms | 0.152 ms |
| `closure_counter` | 8.761 ms | 9.105 ms | 0.283 ms | 8.793 ms | 4.333 ms | 0.144 ms |
| `switch_dispatch` | 5.996 ms | 6.063 ms | 0.239 ms | 12.828 ms | 2.700 ms | 0.252 ms |
| `array_update` | 7.010 ms | 7.290 ms | 0.228 ms | 11.375 ms | 3.133 ms | 0.172 ms |
| `object_update` | 3.317 ms | 3.218 ms | 0.182 ms | 11.715 ms | 2.200 ms | 0.075 ms |
| `string_concat` | 0.263 ms | 0.263 ms | 0.085 ms | 1.801 ms | 5.450 ms | 17.149 ms |

相对 ASL 优化的倍率（越大越慢）：

| 用例 | ASL 优化 | JavaScript | Python | Lua | C# |
|---|---:|---:|---:|---:|---:|
| `for_sum` | 1.00x | 0.58x | 28.52x | 4.29x | 0.71x |
| `while_sum` | 1.00x | 0.44x | 28.57x | 7.08x | 0.49x |
| `fib_rec` | 1.00x | 0.08x | 0.91x | 0.47x | 0.03x |
| `nested_loop` | 1.00x | 0.55x | 32.12x | 6.56x | 0.94x |
| `closure_counter` | 1.00x | 0.03x | 0.97x | 0.48x | 0.02x |
| `switch_dispatch` | 1.00x | 0.04x | 2.12x | 0.45x | 0.04x |
| `array_update` | 1.00x | 0.03x | 1.56x | 0.43x | 0.02x |
| `object_update` | 1.00x | 0.06x | 3.64x | 0.68x | 0.02x |
| `string_concat` | 1.00x | 0.32x | 6.85x | 20.73x | 65.23x |
