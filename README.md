## embedded-log
[![Crates.io](https://img.shields.io/packagist/l/doctrine/orm.svg?style=plastic)](https://github.com/to9/embedded-log/blob/master/LICENSE)
[![Travis](https://img.shields.io/badge/release-2.1.0-blue.svg?style=plastic)](https://github.com/to9/embedded-log/releases)
[![Travis](https://img.shields.io/badge/build-passing-brightgreen.svg?style=plastic)](https://github.com/to9/embedded-log/releases)
[![GitHub Stars](https://img.shields.io/github/stars/to9/embedded-log?style=flat&logo=github)](https://github.com/to9/embedded-log/stargazers)
[![Language](https://img.shields.io/badge/language-C-blue.svg?style=flat)]()

```
                 _              _     _          _   _             
                | |            | |   | |        | | | |            
   ___ _ __ ___ | |__   ___  __| | __| | ___  __| | | | ___   __ _ 
  / _ \ '_ ` _ \| '_ \ / _ \/ _` |/ _` |/ _ \/ _` | | |/ _ \ / _` |
 |  __/ | | | | | |_) |  __/ (_| | (_| |  __/ (_| | | | (_) | (_| |
  \___|_| |_| |_|_.__/ \___|\__,_|\__,_|\___|\__,_| |_|\___/ \__, |
                                                ______        __/ |
                                               |______|      |___/ 
```

## Description

**`embedded-log`** is a small and beautiful embedded log library. With color output, log information can be output to a serial port, screen, FLASH, or to a PC over USB. Written in C99, it works on devices from C51 to ARM with **zero dependencies** (only the C standard library).

### Features

- **Zero dependencies, pure C / pure macro** — only `log_cfg.h`, `log.h`, `log.c`.
- **Length-based output callback** — send the final bytes to UART / DMA / RTT / USB / flash / screen with one function.
- **Runtime level filtering** — `log_set_level()`.
- **Compile-time level trimming** — `LOG_ACTIVE_LEVEL` strips higher-level macros at compile time to save ROM.
- **Color output** — ANSI escape codes, configurable per level.
- **`__func__` / file / line prefix** — every line carries its origin.
- **Conditional & rate-limited logging** — `LOG_*_IF`, `LOG_*_EVERY`.
- **Per-module tags** — `LOG_*_TAG(IMU, ...)` produces a `[IMU]` prefix via `#tag` stringification.
- **Assertion & CHECK family** — `LOG_ASS_*` print actual values on failure.

## View

Log serial output:

<div align=left><img width="593" height="123" src="https://github.com/to9/embedded-log/blob/master/images/log1.png"/></div>

<div align=left><img width="592" height="218" src="https://github.com/to9/embedded-log/blob/master/images/log2.png"/></div>

## Quick start

#### 1. Add three files to your project

- `log_cfg.h`, `log.h`, `log.c`

#### 2. Init the log

Define an output buffer (e.g. 512 bytes) and a `log_cfg_t`, then call **`log_init`**. The `put` callback receives the final output (with its length).

```c
static char g_log_buff[512];

static void MID_LOG_Put(const char *data, size_t len); /* see below */

const log_cfg_t g_log_cfg = {
    .buffer      = g_log_buff,
    .buffer_size = sizeof(g_log_buff),
    .put         = MID_LOG_Put,
    .level       = LOG_LEVEL_VERBOSE,
};

log_init(&g_log_cfg);
```

#### 3. Log levels

```c
typedef int LogLevel;   // macros used for compile-time trimming

#define LOG_LEVEL_CLOSE    0
#define LOG_LEVEL_ASSERT   1
#define LOG_LEVEL_ERROR    2
#define LOG_LEVEL_WARNING  3
#define LOG_LEVEL_INFO     4
#define LOG_LEVEL_DEBUG    5
#define LOG_LEVEL_VERBOSE  6
```

Levels are ordered: a larger value means *more verbose*. A message is emitted only when `log_get_level() >= level`.

Set the level at runtime (default `LOG_LEVEL_VERBOSE`):

```c
log_set_level(LOG_LEVEL_ERROR);
```

#### 4. Output backends

```c
// Serial port
void MID_LOG_Put(const char *data, size_t len) {
    HAL_UART_Send((uint8_t *)data, len);
}

// USB / screen / flash
void MID_LOG_Put(const char *data, size_t len) {
    HID_USB_WriteData((uint8_t *)data, len);
}
void MID_LOG_Put(const char *data, size_t len) {
    MID_TFT_DisInfo_n((uint8_t *)data, len, 0, 0);
}
void MID_LOG_Put(const char *data, size_t len) {
    MID_FlashWrite(0x8000, (uint8_t *)data, len);
}
```

> `size_t` requires `<stddef.h>`.

#### 5. Thread safety & timestamps (optional)

`log_cfg_t` also takes `lock` / `unlock` / `time` hooks. `lock`/`unlock` guard the shared output buffer; `time` prepends a `[ms]` prefix to text logs (hex output is not stamped). Leave them `NULL` to keep the original single-thread behavior.

FreeRTOS example:

```c
static SemaphoreHandle_t log_mtx;

static void my_lock(void) {
  xSemaphoreTake(log_mtx, portMAX_DELAY);
}
static void my_unlock(void) {
  xSemaphoreGive(log_mtx);
}
static unsigned long my_time(void) {
  return xTaskGetTickCount() * portTICK_PERIOD_MS;  // ms
}

void app_log_init(void) {
  static char log_buf[512];
  log_mtx = xSemaphoreCreateMutex();

  log_cfg_t cfg = {
    .buffer      = log_buf,
    .buffer_size = sizeof(log_buf),
    .put         = uart_put,          // UART / DMA / RTT
    .level       = LOG_LEVEL_INFO,
    .lock        = my_lock,
    .unlock      = my_unlock,
    .time        = my_time,           // NULL = no timestamp
  };
  log_init(&cfg);
}
```

On bare metal (no RTOS), disable interrupts instead:

```c
static void my_lock(void)   { __disable_irq(); }
static void my_unlock(void) { __enable_irq(); }
```

> The lock is non-reentrant and the buffer is a single shared buffer — do not call log macros from inside the `put` callback.

## API reference

Every line is printed as:

```
[TAG] file.c(line) func: message
```

e.g. `[INF] test.c(88) demo: info message` (plus color codes and a newline when enabled).

### Basic log macros

```c
LOG_ASS(sensors == 1);
LOG_ASS_MSG(sensors == 1, "assert message: %s, len: %d", buff, sizeof(buff));
LOG_ERR("recv data error!");
LOG_WRN("The file system is not initialized.");
LOG_INF("init file system ok.");
LOG_DBG("Msg recv length: %d", u16DataLen);
LOG_VBS("verbose message");
```

Each level also has a hex-dump variant (`LOG_ERR_HEX`, `LOG_WRN_HEX`, `LOG_INF_HEX`, `LOG_DBG_HEX`, `LOG_VBS_HEX`, and `LOG_ASS_HEX`):

```c
LOG_ASS_HEX(sensors == 1, "assert message hex", buff, 32);
LOG_ERR_HEX("BT Msg:", g_BtMsgBufCom, u16DataLen);
```

### Conditional / rate-limited

```c
LOG_INF_IF(cond, "only when cond");        // cond true  -> print
LOG_INF_EVERY(100, "every 100 calls");     // print on every 100th call at this call site
```

`LOG_*_IF` and `LOG_*_EVERY` exist for every level (`ERR` / `WRN` / `INF` / `DBG` / `VBS`).

### Per-module tag

`LOG_*_TAG` stringifies the module name at compile time into a `[tag]` prefix, replacing the level tag:

```c
LOG_INF_TAG(IMU, "accel = %d", accel);   // -> [IMU] file.c(line) func: accel = ...
LOG_ERR_TAG(GPS, "no fix");              // -> [GPS] file.c(line) func: no fix
```

> `IMU` / `GPS` are bare identifiers (no quotes) — `#tag` turns them into strings. Available for all five levels: `LOG_ERR_TAG` / `LOG_WRN_TAG` / `LOG_INF_TAG` / `LOG_DBG_TAG` / `LOG_VBS_TAG`.

### Assertions & CHECK family

```c
LOG_ASS_EQ(a, b);      // a == b, else prints (a vs b)
LOG_ASS_NE(a, b);      // a != b
LOG_ASS_LT(a, b);      // a <  b
LOG_ASS_LE(a, b);      // a <= b
LOG_ASS_GT(a, b);      // a >  b
LOG_ASS_GE(a, b);      // a >= b
LOG_ASS_NOTNULL(p);    // p != NULL
LOG_ASS_STREQ(s1, s2); // strcmp(s1, s2) == 0
LOG_ASS_STRNE(s1, s2); // strcmp(s1, s2) != 0
LOG_ASS_NEAR(x, y, 0.01); // |x - y| <= 0.01 (double)
LOG_ASS_INDEX(i, arr); // i < sizeof(arr)/sizeof(arr[0])
LOG_ASS_BOUND(n, arr); // n <= sizeof(arr)/sizeof(arr[0])
```

Unlike `LOG_ASS` (which only prints the expression), the CHECK macros print the actual values on failure, e.g. `assert: 'a == b' failed. (1 vs 2)`.

## Configuration

Edit `log_cfg.h`, or override the same macros with `-D` on the compiler command line.

| Macro | Default | Meaning |
|---|---|---|
| `LOG_DISABLE` | undefined | Compile out all logging (every macro becomes empty). |
| `LOG_ACTIVE_LEVEL` | `LOG_LEVEL_VERBOSE` | Compile-time trimming: macros above this level become empty statements. |
| `LOG_COLOR_ENABLE` | defined | Enable ANSI color output. |
| `LOG_TAGS_ENABLE` | defined | Print the level tag (`[INF]`, `[ERR]`, …). |
| `LOG_NEWLINE_ENABLE` | defined | Append a newline to each line. |
| `LOG_NEWLINE` | `"\r\n"` | Newline string to use. |
| `LOG_FILE_FULL_PATH` | defined | Print full `__FILE__`; otherwise only the base name. |
| `LOG_STRCHR_SYS` | undefined | Use the system `strrchr` for base-name extraction (otherwise a built-in one). |
| `LOG_VSNPRINTF` | `vsnprintf` | Override with a lightweight formatter (e.g. tinyprintf) to shrink size. |

Customize per-level colors with `LOG_ASS_COLOR`, `LOG_ERR_COLOR`, `LOG_WRN_COLOR`, `LOG_INF_COLOR`, `LOG_DBG_COLOR`, and the `*_HEX_COLOR` variants.

### Compile-time trimming

Runtime `log_set_level()` only *skips* output — the code is still in ROM. `LOG_ACTIVE_LEVEL` removes higher-level macros **at compile time**, so both the call and its format string are gone:

```c
// keep only ASSERT / ERROR / WARNING; INFO / DEBUG / VERBOSE become empty
#define LOG_ACTIVE_LEVEL LOG_LEVEL_WARNING
```

or pass it on the command line:

```
-DLOG_ACTIVE_LEVEL=LOG_LEVEL_WARNING
```

## PC Tool

- **SecureCRT**
  📢: no color support — `LOG_COLOR_ENABLE` should be disabled.
- **AccessPort**
  📢: no color support — `LOG_COLOR_ENABLE` should be disabled.
- **MobaXterm**
  Supports color output.

## License

Copyright (c) 2017-present, G.D.
