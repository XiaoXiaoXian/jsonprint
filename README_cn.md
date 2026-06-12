![C99](https://img.shields.io/badge/C-C99-blue.svg)

![MIT](https://img.shields.io/badge/license-MIT-green.svg)

![500 LOC](https://img.shields.io/badge/size-~500%20LOC-lightgrey.svg)

# jsonprint

> 面向嵌入式 C 的零内存分配 JSON 序列化器。调用方提供缓冲区,流式 API,单个 `.h` + `.c` 文件。

---

## 内存模型

**无 `malloc`,无 `free`,无 `realloc` — 一次也没有。**

---

## 快速开始

```c
#include "jsonprint.h"

void send_telemetry(int temp, int humidity) {
    char buf[128];
    char *json = jsonprint_init(buf, sizeof(buf))
        ->begin()
            ->dec_signed("temp", temp)
            ->dec_signed("humidity", humidity)
            ->str("unit", "C")
        ->end();

    if (json) {
        printf(json);
    }
}
```

编译:

```sh
gcc -c jsonprint.c && gcc -o app your_code.c jsonprint.o
```

**预期输出:** `{"temp":23,"humidity":60,"unit":"C"}`

---

## API 参考

### 初始化 (1)

| 函数 | 说明 |
| --- | --- |
| `jsonprint_init(buf, size)` | 将单例句柄绑定到你的缓冲区。返回句柄用于链式调用。 |

### 对象框架 (2)

| 方法 | 说明 |
| --- | --- |
| `->begin()` | 写入 `{`,返回句柄。必须最先调用。 |
| `->end()` | 写入 `}`,返回 `char*` 指向完成的 JSON 字符串。出错时返回 `NULL`。 |

### 标量字段 (6)

每个方法均返回句柄。首个字段不添加前导逗号;后续字段自动添加 `,`。

| 签名 | 输出 |
| --- | --- |
| `->dec_signed("k", -42)` | `"k":-42` |
| `->dec_unsigned("k", 42)` | `"k":42` |
| `->dec_string_signed("k", -42)` | `"k":"-42"` |
| `->dec_string_unsigned("k", 42)` | `"k":"42"` |
| `->dec_float("k", 3.14f)` | `"k":3.1`   *(%.2g)* |
| `->str("k", "hello")` | `"k":"hello"` |
| `->str("k", NULL)` | `"k":null` |

### 数组字段 (6)

`number` 为元素个数。各数组内部自动处理元素间的逗号分隔。

| 签名 | 输出 |
| --- | --- |
| `->array_dec_signed("k", arr, 3)` | `"k":[1,2,3]` |
| `->array_dec_unsigned("k", arr, 3)` | `"k":[1,2,3]` |
| `->array_dec_string_signed("k", arr, 3)` | `"k":["1","2","3"]` |
| `->array_dec_string_unsigned("k", arr, 3)` | `"k":["1","2","3"]` |
| `->array_dec_float("k", arr, 3)` | `"k":[1.1,2.2,3.3]` |
| `->array_str("k", arr, 3)` | `"k":["a","b","c"]` |

---

## 错误处理

以下三种情况会触发错误:

| 条件 | 后果 |
| --- | --- |
| `snprintf` 编码失败 | 内部状态被污染,`_current` 置为 `NULL` |
| 缓冲区溢出(写入将超出 `_tail`) | 同上 |
| 字段方法调用前未调用 `begin()` | 同上 |

错误发生后:

- 后续所有字段写入变为 **无操作** — 链式调用不会中断
- `end()` 返回 `NULL`
- 缓冲区内容为未定义状态

**务必检查** `end()` **的返回值:**

```c
char *json = jsonprint_init(buf, sizeof(buf))
    ->begin()
        ->dec_signed("a", a)
    ->end();

if (!json) {
    // 缓冲区太小,或 snprintf 失败
    // 此处编写恢复逻辑:加大缓冲区、丢弃字段、或记录错误
}
```

---

## 局限性

| 局限性 | 原因 |
| --- | --- |
| **仅支持扁平对象。** 不支持嵌套 `{}` 或 `[[]]`。 | 在 MCU 场景中,遥测和配置负载几乎总是扁平的键值结构。嵌套会增加复杂度和代码体积,而大多数嵌入式场景并不需要。 |
| **不做字符串转义。** 字符串中的 `"`、`\` 和控制字符将产生非法 JSON。 | 在嵌入式固件中,字段值几乎总是已知安全的 — 传感器读数、错误码、设备 ID。如需转义,在源头预处理,或保持数值洁净。 |
| **单例句柄。** 非线程安全。 | 一次只能进行一个序列化操作。如需并发序列化,请在临界区内完成或缓冲结果。 |
| **不做 JSON 解析。** | 此库只写 JSON,不读 JSON。 |
| **浮点格式固定为** `%.2g`**。** | 一致、可预测,对传感器精度足够。 |
| **无 pretty-print / 缩进。** | 紧凑输出节省缓冲区空间和带宽。如需缩进,通过 `jq` 或上位机工具处理。 |

---

## 集成方式

### 方式一 — 复制文件

```sh
cp jsonprint.h jsonprint.c your-project/lib/
```

### 方式二 — 加入 Makefile

```makefile
obj/jsonprint.o: lib/jsonprint.c lib/jsonprint.h
	$(CC) $(CFLAGS) -c -o $@ $<

app.elf: obj/main.o obj/jsonprint.o
	$(CC) $(LDFLAGS) -o $@ $^
```

### 方式三 — CMake(如果你的项目使用)

```cmake
add_library(jsonprint jsonprint.c)
target_link_libraries(your_app jsonprint)
```

无需包管理器,无需除 C99 编译器和 `stdio.h` 之外的任何依赖。

---

## 示例:传感器遥测

一段贴近真实固件代码的示例,组合了多种字段类型、数组和错误处理:

```c
#include "jsonprint.h"

void publish_device_status(float temp, float humidity,
                           int *error_codes, size_t num_errors,
                           const char *device_id) {
    static char buf[256];

    char *json = jsonprint_init(buf, sizeof(buf))
        ->begin()
            ->dec_float("temp_c", temp)
            ->dec_float("humidity_pct", humidity)
            ->dec_unsigned("uptime_s", hal_uptime_seconds())
            ->str("device_id", device_id)
            ->array_dec_signed("errors", error_codes, num_errors)
        ->end();

    if (json) {
        cloud_upload(json);
    } else {
        // 缓冲区不足 — 增大 buf 尺寸,
        // 或丢弃非关键字段后重试。
    }
}
```

---

## 常见问题

**Q: 它用** `malloc` **吗?**
A: 不用。你提供缓冲区,jprint 往里写。搜索源码 — 你找不到 `malloc`、`free` 或 `realloc`。

**Q: 能序列化嵌套对象吗?**
A: 不能。jsonprint 写入扁平的键值对象。如果你需要 `{"a":{"b":1}}`,考虑用扁平替代方案(`{"a.b":1}` 或多条消息)是否满足你的协议。

**Q: 缓冲区太小会怎样?**
A: `end()` 返回 `NULL`。不会产生部分输出,不会破坏缓冲区。增大缓冲区或减少字段数量。

**Q: 线程安全吗?**
A: 不安全。jsonprint 使用单个静态实例。从一个线程调用(若必须共享,用互斥锁包裹调用)。

**Q: 如何加入我的项目?**
A: 把 `jsonprint.h` 和 `jsonprint.c` 丢进源码树。就这样。

**Q: 需要什么 C 标准?**
A: C99 或更高。使用了 `snprintf`、指定初始化器和 `stdint.h` — 所有现代 MCU 工具链均可获得。

---

## 许可证

MIT
