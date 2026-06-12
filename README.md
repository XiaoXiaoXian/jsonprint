![C99](https://img.shields.io/badge/C-C99-blue.svg)

![MIT](https://img.shields.io/badge/license-MIT-green.svg)

![500 LOC](https://img.shields.io/badge/size-~500%20LOC-lightgrey.svg)

# jsonprint

> Zero-allocation JSON serializer for embedded C. Caller-provided buffer, fluent API, single `.h` + `.c` file.

---

## Memory Model

**No** `malloc`**, no** `free`**, no** `realloc` **— not even once.**

---

## Quick Start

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

Build:

```sh
gcc -c jsonprint.c && gcc -o app your_code.c jsonprint.o
```

**Expect:** `{"temp":23,"humidity":60,"unit":"C"}`

---

## API Reference

### Initialization (1)

| Function | Description |
| --- | --- |
| `jsonprint_init(buf, size)` | Bind the singleton to your buffer. Returns the handle for chaining. |

### Object Framing (2)

| Method | Description |
| --- | --- |
| `->begin()` | Write `{`, return handle. Must be called first. |
| `->end()` | Write `}`, return `char*` to completed JSON string. Returns `NULL` on error. |

### Scalar Fields (6)

Each method returns the handle. First field is written without a leading comma; subsequent fields get a leading `,` automatically.

| Signature | Output |
| --- | --- |
| `->dec_signed("k", -42)` | `"k":-42` |
| `->dec_unsigned("k", 42)` | `"k":42` |
| `->dec_string_signed("k", -42)` | `"k":"-42"` |
| `->dec_string_unsigned("k", 42)` | `"k":"42"` |
| `->dec_float("k", 3.14f)` | `"k":3.1`   *(%.2g)* |
| `->str("k", "hello")` | `"k":"hello"` |
| `->str("k", NULL)` | `"k":null` |

### Array Fields (6)

`number` is the count of elements. Each array internally handles comma separation between elements.

| Signature | Output |
| --- | --- |
| `->array_dec_signed("k", arr, 3)` | `"k":[1,2,3]` |
| `->array_dec_unsigned("k", arr, 3)` | `"k":[1,2,3]` |
| `->array_dec_string_signed("k", arr, 3)` | `"k":["1","2","3"]` |
| `->array_dec_string_unsigned("k", arr, 3)` | `"k":["1","2","3"]` |
| `->array_dec_float("k", arr, 3)` | `"k":[1.1,2.2,3.3]` |
| `->array_str("k", arr, 3)` | `"k":["a","b","c"]` |

---

## Error Handling

Three conditions cause an error:

| Condition | Consequence |
| --- | --- |
| `snprintf` encoding failure | Internal state poisoned, `_current` set to `NULL` |
| Buffer overflow (write would exceed `_tail`) | Same as above |
| `begin()` not called before field methods | Same as above |

When an error occurs:

- All subsequent field writes become **no-ops** — the chain never breaks
- `end()` returns `NULL`
- The buffer contents are undefined

**Always check the return value of** `end()`**:**

```c
char *json = jsonprint_init(buf, sizeof(buf))
    ->begin()
        ->dec_signed("a", a)
    ->end();

if (!json) {
    // buffer too small, or snprintf failed
    // your recovery code here: enlarge buffer, drop fields, or log error
}
```

---

## Limitations

| Limitation | Why |
| --- | --- |
| **Flat objects only.** No nested `{}` or `[[]]`. | On MCUs, telemetry and config payloads are almost always flat key-value structures. Nesting would add complexity and code size that most embedded use cases don't need. |
| **No string escaping.** `"`, `\`, and control characters in strings will produce invalid JSON. | In embedded firmware, your field values are almost always known-safe — sensor readings, error codes, device IDs. Pre-escape at the source if needed, or keep values clean. |
| **Singleton only.** Not thread-safe. | One serialization at a time. If you need concurrent serialization, serialize in a critical section or buffer the result. |
| **No JSON parsing.** | This library writes JSON. It does not read it. |
| **Float format is fixed at** `%.2g`**.** | Consistent, predictable, and sufficient for sensor precision. |
| **No pretty-print / indentation.** | Compact output saves buffer space and bandwidth. If you need indentation, pipe through `jq` or your host-side tool. |

---

## Integration

### Method 1 — Copy the files

```sh
cp jsonprint.h jsonprint.c your-project/lib/
```

### Method 2 — Add to your Makefile

```makefile
obj/jsonprint.o: lib/jsonprint.c lib/jsonprint.h
	$(CC) $(CFLAGS) -c -o $@ $<

app.elf: obj/main.o obj/jsonprint.o
	$(CC) $(LDFLAGS) -o $@ $^
```

### Method 3 — CMake (if your project uses it)

```cmake
add_library(jsonprint jsonprint.c)
target_link_libraries(your_app jsonprint)
```

No package managers, no dependencies beyond a C99 compiler and `stdio.h`.

---

## Example: Sensor Telemetry

A realistic firmware code snippet combining multiple field types, arrays, and error handling:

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
        // Buffer exhausted — increase buf size, or
        // drop non-critical fields and retry.
    }
}
```

---

## FAQ

**Q: Does it use** `malloc`**?**
A: No. You provide the buffer. jsonprint writes into it. Grep the source — you will not find `malloc`, `free`, or `realloc`.

**Q: Can I serialize nested objects?**
A: No. jsonprint writes flat key-value objects. If you need `{"a":{"b":1}}`, consider whether a flat alternative (`{"a.b":1}` or multiple messages) works for your protocol.

**Q: What happens if my buffer is too small?**
A: `end()` returns `NULL`. No partial output, no buffer corruption. Increase your buffer size or reduce the number of fields.

**Q: Is it thread-safe?**
A: No. jsonprint uses a single static instance. Call it from one thread (or wrap calls in a mutex if you must share it).

**Q: How do I add it to my project?**
A: Drop `jsonprint.h` and `jsonprint.c` into your source tree. That's it.

**Q: What C standard does it require?**
A: C99 or later. Uses `snprintf`, designated initializers, and `stdint.h` — all available on any modern MCU toolchain.

---

## License

MIT