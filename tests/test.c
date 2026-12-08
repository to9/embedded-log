#include "log.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* 在 PC 上模拟 MCU 的串口后端：真实固件里这里应写入 UART/DMA/RTT 等。
 * 此处改为写入内存缓冲，便于自动断言。 */
static char g_out[2048];
static unsigned int g_out_len = 0;
static int g_fail = 0;

static void MID_LOG_Put(const char *data, size_t len) {
  if (g_out_len + len + 1 < sizeof(g_out)) {
    memcpy(g_out + g_out_len, data, len);
    g_out_len += (unsigned int)len;
    g_out[g_out_len] = '\0';
  }
}

/* 直接打印到终端的后端，用于演示原始日志输出效果 */
static void MID_LOG_Print(const char *data, size_t len) {
  fwrite(data, 1, len, stdout);
}

/* 用于验证 lock/unlock/time 钩子是否被调用 */
static int g_lock_calls = 0;
static int g_unlock_calls = 0;
static void test_lock(void) { g_lock_calls++; }
static void test_unlock(void) { g_unlock_calls++; }
static unsigned long test_time(void) { return 12345UL; }

/*
 * 真实固件（FreeRTOS）示例：加锁保护共享缓冲 + 时间戳。
 * 注意：下面代码依赖 FreeRTOS，仅作参考，不能在本 PC 单测里编译。
 *
 * static SemaphoreHandle_t log_mtx;
 * static void my_lock(void) { xSemaphoreTake(log_mtx, portMAX_DELAY); }
 * static void my_unlock(void) { xSemaphoreGive(log_mtx); }
 * static unsigned long my_time(void) { return xTaskGetTickCount() * portTICK_PERIOD_MS; }
 *
 * void app_log_init(void) {
 *   static char log_buf[512];
 *   log_mtx = xSemaphoreCreateMutex();
 *   log_cfg_t cfg = {
 *     .buffer      = log_buf,
 *     .buffer_size = sizeof(log_buf),
 *     .put         = uart_put,          // UART / DMA / RTT
 *     .level       = LOG_LEVEL_INFO,
 *     .lock        = my_lock,
 *     .unlock      = my_unlock,
 *     .time        = my_time,           // NULL = 不输出时间戳
 *   };
 *   log_init(&cfg);
 * }
 *
 * 裸机（无 RTOS）：用关/开中断代替互斥量
 * static void my_lock(void)   { __disable_irq(); }
 * static void my_unlock(void) { __enable_irq(); }
 */

static void init_log(char *buf, size_t size, log_put_fn put) {
  log_cfg_t cfg = {
      .buffer = buf,
      .buffer_size = size,
      .put = put,
      .level = LOG_LEVEL_VERBOSE,
  };
  log_init(&cfg);
}

static void reset_out(void) {
  g_out[0] = '\0';
  g_out_len = 0;
}

static void check_contains(const char *what) {
  if (strstr(g_out, what) == NULL) {
    printf("  FAIL: expect '%s', got: %s\n", what, g_out);
    g_fail++;
  } else {
    printf("  OK:   '%s'\n", what);
  }
}

static void check_empty(void) {
  if (g_out_len != 0) {
    printf("  FAIL: expect empty output, got: %s\n", g_out);
    g_fail++;
  } else {
    printf("  OK:   (empty)\n");
  }
}

static void check_not_contains(const char *what) {
  if (strstr(g_out, what) != NULL) {
    printf("  FAIL: unexpected '%s', got: %s\n", what, g_out);
    g_fail++;
  } else {
    printf("  OK:   (no '%s')\n", what);
  }
}

static unsigned int count_occurs(const char *what) {
  unsigned int cnt = 0;
  const char *p = g_out;
  while ((p = strstr(p, what)) != NULL) {
    cnt++;
    p++;
  }
  return cnt;
}

static void check_count(const char *what, unsigned int expect) {
  unsigned int got = count_occurs(what);
  if (got != expect) {
    printf("  FAIL: expect '%s' x%u, got x%u: %s\n", what, expect, got, g_out);
    g_fail++;
  } else {
    printf("  OK:   '%s' x%u\n", what, got);
  }
}

static void demo(void) {
  char log_buf[512];
  uint8_t buff[32] = "123456778abcdef2222";
  uint32_t sensors = 0u;

  /* 带时间戳的日志示例：配置 time 钩子后，文本日志自动带 [ms] 前缀 */
  {
    log_cfg_t tcfg = {
        .buffer = log_buf,
        .buffer_size = sizeof(log_buf),
        .put = MID_LOG_Print,
        .level = LOG_LEVEL_INFO,
        .time = test_time,
    };
    log_init(&tcfg);
    LOG_INF_TAG(IMU, "timestamped log (time hook demo)");
  }

  init_log(log_buf, sizeof(log_buf), MID_LOG_Print);

  LOG_VBS("verbose message");
  LOG_VBS_HEX("verbose message hex", buff, 32);
  LOG_INF("info message");
  LOG_INF_HEX("info message hex\r\n", buff, 32);
  LOG_DBG("debug message");
  LOG_DBG_HEX("debug message hex", buff, 32);
  LOG_WRN("warning message");
  LOG_WRN_HEX("warning message hex", buff, 32);
  LOG_ERR("error message");
  LOG_ERR_HEX("error message hex", buff, 32);
  LOG_ASS(sensors == 1);
  LOG_ASS_MSG(sensors == 1, "assert message: %s, len: %d", (const char *)buff,
              (int)sizeof(buff));
  LOG_ASS_HEX(sensors == 1, "assert message hex", buff, 32);
  log_set_level(LOG_LEVEL_WARNING);
  LOG_VBS("verbose message");
  LOG_VBS_HEX("verbose message hex", buff, 32);
  LOG_INF("info message");
  LOG_INF_HEX("info message hex", buff, 32);
  LOG_DBG("debug message");
  LOG_DBG_HEX("debug message hex", buff, 32);
  LOG_WRN("warning message");
  LOG_WRN_HEX("warning message hex", buff, 32);
  LOG_ERR("error message");
  LOG_ERR_HEX("error message hex", buff, 32);
  LOG_ASS(sensors == 1);
  LOG_ASS_MSG(sensors == 1, "assert message: %s, len: %d", (const char *)buff,
              (int)sizeof(buff));
  LOG_ASS_HEX(sensors == 1, "assert message hex", buff, 32);
  log_set_level(LOG_LEVEL_ERROR);
  LOG_VBS("verbose message");
  LOG_VBS_HEX("verbose message hex", buff, 32);
  LOG_INF("info message");
  LOG_INF_HEX("info message hex", buff, 32);
  LOG_DBG("debug message");
  LOG_DBG_HEX("debug message hex", buff, 32);
  LOG_WRN("warning message");
  LOG_WRN_HEX("warning message hex", buff, 32);
  LOG_ERR("error message");
  LOG_ERR_HEX("error message hex", buff, 32);
  LOG_ASS(sensors == 1);
  LOG_ASS_MSG(sensors == 1, "assert message: %s, len: %d", (const char *)buff,
              (int)sizeof(buff));
  LOG_ASS_HEX(sensors == 1, "assert message hex", buff, 32);
}

int main(void) {
  char log_buf[256];
  uint8_t buf[32];

  for (unsigned int i = 0; i < sizeof(buf); i++) {
    buf[i] = (uint8_t)i;
  }

  init_log(log_buf, sizeof(log_buf), MID_LOG_Put);

  /* 1. hex 地址修复：32 字节应输出 0000 / 0010 两行，而非 0000 / 0001 */
  printf("[1] hex 32 bytes -> 0000 / 0010\n");
  reset_out();
  log_write_hex(LOG_LEVEL_VERBOSE, buf, 32, NULL);
  check_contains("0000  00 01 02 03");
  check_contains("0010  10 11 12 13");

  /* 2. 断言遵守等级：CLOSE 时不再输出 */
  printf("[2] assert suppressed at CLOSE\n");
  log_set_level(LOG_LEVEL_CLOSE);
  reset_out();
  LOG_ASS(0);
  LOG_ASS_MSG(0, "should not appear");
  check_empty();

  /* 3. 断言在 ERROR 等级恢复输出 */
  printf("[3] assert visible at ERROR\n");
  log_set_level(LOG_LEVEL_ERROR);
  reset_out();
  LOG_ASS(0);
  check_contains("assert");

  /* 4. 等级过滤：DEBUG 在 ERROR 等级不输出 */
  printf("[4] DEBUG suppressed at ERROR\n");
  reset_out();
  LOG_DBG("debug should not appear");
  check_empty();

  /* 5. 正常打印 */
  printf("[5] LOG_ERR prints\n");
  reset_out();
  LOG_ERR("recv data error! code=%d", 42);
  check_contains("recv data error! code=42");

  /* 6. LOG_*_IF：条件为真输出，为假不输出 */
  printf("[6] LOG_INF_IF true prints, false hides\n");
  log_set_level(LOG_LEVEL_INFO);
  reset_out();
  LOG_INF_IF(1, "if-true shows");
  check_contains("if-true shows");
  reset_out();
  LOG_INF_IF(0, "if-false hidden");
  check_empty();

  /* 7. LOG_*_EVERY：每 N 次调用打印 1 次（同一调用点循环累计） */
  printf("[7] LOG_INF_EVERY(3) prints 3 times in 9 calls\n");
  reset_out();
  for (int i = 0; i < 9; i++) {
    LOG_INF_EVERY(3, "every-3 tick");
  }
  check_count("every-3 tick", 3);

  /* 8. LOG_*_EVERY：n=1 退化为每次都打印 */
  printf("[8] LOG_INF_EVERY(1) prints every call\n");
  reset_out();
  for (int i = 0; i < 3; i++) {
    LOG_INF_EVERY(1, "every-1 tick");
  }
  check_count("every-1 tick", 3);

  /* 9. __func__ 前缀：LOG_ERR 输出包含函数名 "main:" */
  printf("[9] __func__ prefix\n");
  log_set_level(LOG_LEVEL_ERROR);
  reset_out();
  LOG_ERR("func check");
  check_contains("main:");

  /* 10. CHECK 比较断言：LOG_ASS_EQ 真不输出，假输出两侧值 */
  printf("[10] LOG_ASS_EQ true/false\n");
  log_set_level(LOG_LEVEL_ERROR);
  reset_out();
  LOG_ASS_EQ(1, 1);
  check_empty();
  reset_out();
  LOG_ASS_EQ(1, 2);
  check_contains("1 == 2");
  check_contains("(1 vs 2)");

  /* 11. CHECK 断言族：NOTNULL / STREQ / STRNE / NEAR / INDEX / BOUND 真/假 */
  printf("[11] CHECK family true/false\n");
  log_set_level(LOG_LEVEL_ERROR);
  {
    int x = 5;
    int arr[4] = {0};
    const char *s = "hello";

    reset_out();
    LOG_ASS_NOTNULL(&x);
    LOG_ASS_STREQ(s, "hello");
    LOG_ASS_STRNE(s, "world");
    LOG_ASS_NEAR(1.0, 1.05, 0.1);
    LOG_ASS_INDEX(2, arr);
    LOG_ASS_BOUND(4, arr);
    check_empty();

    reset_out();
    LOG_ASS_NOTNULL(NULL);
    check_contains("must be non-NULL");

    reset_out();
    LOG_ASS_STREQ(s, "world");
    check_contains("\"hello\" vs \"world\"");

    reset_out();
    LOG_ASS_STRNE(s, "hello");
    check_contains("\"hello\" vs \"hello\"");

    reset_out();
    LOG_ASS_NEAR(1.0, 2.0, 0.1);
    check_contains("(1 vs 2, margin 0.1)");

    reset_out();
    LOG_ASS_INDEX(4, arr);
    check_contains("out of range");

    reset_out();
    LOG_ASS_BOUND(5, arr);
    check_contains("exceeds bound");
  }

  /* 12. LOG_*_TAG：模块名前缀 [IMU] 替换等级 tag */
  printf("[12] LOG_*_TAG module prefix\n");
  log_set_level(LOG_LEVEL_INFO);
  reset_out();
  LOG_INF_TAG(IMU, "accel=%d", 42);
  check_contains("[IMU]");
  check_contains("accel=42");
  log_set_level(LOG_LEVEL_ERROR);
  reset_out();
  LOG_ERR_TAG(GPS, "no fix");
  check_contains("[GPS]");
  check_contains("no fix");

  /* 13. LOG_ASS 真值 / LOG_ASS_MSG / LOG_ASS_HEX 失败输出 */
  printf("[13] LOG_ASS / LOG_ASS_MSG / LOG_ASS_HEX\n");
  log_set_level(LOG_LEVEL_ERROR);
  reset_out();
  LOG_ASS(1);
  check_empty();
  reset_out();
  LOG_ASS_MSG(0, "extra=%d", 7);
  check_contains("assert");
  check_contains("extra=7");
  {
    uint8_t h[2] = {0xAB, 0xCD};
    reset_out();
    LOG_ASS_HEX(0, "dump", h, 2);
    check_contains("dump");
    check_contains("ab cd");
  }

  /* 14. 其余比较断言 NE/LT/LE/GT/GE */
  printf("[14] LOG_ASS_NE/LT/LE/GT/GE\n");
  log_set_level(LOG_LEVEL_ERROR);
  reset_out();
  LOG_ASS_NE(1, 1);
  check_contains("1 != 1");
  check_contains("(1 vs 1)");
  reset_out();
  LOG_ASS_LT(2, 1);
  check_contains("2 < 1");
  reset_out();
  LOG_ASS_LE(2, 1);
  check_contains("2 <= 1");
  reset_out();
  LOG_ASS_GT(1, 2);
  check_contains("1 > 2");
  reset_out();
  LOG_ASS_GE(1, 2);
  check_contains("1 >= 2");
  reset_out();
  LOG_ASS_NE(1, 2);
  check_empty();

  /* 15. LOG_*_HEX：消息 + hex 内容 */
  printf("[15] LOG_*_HEX prints msg + hex\n");
  log_set_level(LOG_LEVEL_INFO);
  {
    uint8_t d[4] = {0xDE, 0xAD, 0xBE, 0xEF};
    reset_out();
    LOG_INF_HEX("mem:", d, 4);
    check_contains("mem:");
    check_contains("de ad be ef");
  }

  /* 16. LOG_*_TAG：WRN/DBG/VBS 模块前缀 */
  printf("[16] LOG_WRN/DBG/VBS TAG\n");
  log_set_level(LOG_LEVEL_VERBOSE);
  reset_out();
  LOG_WRN_TAG(TMP, "w");
  check_contains("[TMP]");
  check_contains("w");
  reset_out();
  LOG_DBG_TAG(NET, "d");
  check_contains("[NET]");
  reset_out();
  LOG_VBS_TAG(MEM, "v");
  check_contains("[MEM]");

  /* 17. 各等级打印对应 tag */
  printf("[17] each level prints its tag\n");
  log_set_level(LOG_LEVEL_VERBOSE);
  reset_out();
  LOG_ERR("e");
  check_contains("[ERR]");
  reset_out();
  LOG_WRN("w");
  check_contains("[WRN]");
  reset_out();
  LOG_INF("i");
  check_contains("[INF]");
  reset_out();
  LOG_DBG("d");
  check_contains("[DBG]");
  reset_out();
  LOG_VBS("v");
  check_contains("[VBS]");

  /* 18. 等级设置/读取往返 */
  printf("[18] log_set/get level round-trip\n");
  log_set_level(LOG_LEVEL_WARNING);
  if (log_get_level() != LOG_LEVEL_WARNING) {
    printf("  FAIL: level round-trip\n");
    g_fail++;
  } else {
    printf("  OK:   level round-trip\n");
  }

  /* 19. log_init(NULL) 与缓冲截断（不越界） */
  printf("[19] log_init(NULL) and truncation\n");
  log_init(NULL);
  {
    char tiny[24];
    init_log(tiny, sizeof(tiny), MID_LOG_Put);
    log_set_level(LOG_LEVEL_ERROR);
    reset_out();
    LOG_ERR("LONGMARKER_abcdefghijklmnopqrstuvwxyz");
    check_not_contains("LONGMARKER");
  }
  init_log(log_buf, sizeof(log_buf), MID_LOG_Put);

  /* 20. IF / EVERY 作用于其他等级 */
  printf("[20] LOG_ERR_IF / LOG_WRN_EVERY\n");
  log_set_level(LOG_LEVEL_WARNING);
  reset_out();
  LOG_ERR_IF(1, "err-if");
  check_contains("err-if");
  reset_out();
  LOG_ERR_IF(0, "err-if-no");
  check_empty();
  reset_out();
  for (int i = 0; i < 6; i++) {
    LOG_WRN_EVERY(2, "wrn-every");
  }
  check_count("wrn-every", 3);

  /* 21. 颜色转义序列存在（默认开启颜色） */
  printf("[21] color escape codes\n");
  log_set_level(LOG_LEVEL_ERROR);
  reset_out();
  LOG_ERR("color");
  check_contains("\x1B[");

  /* 22. lock/unlock 钩子被调用，时间戳仅文本日志输出 */
  printf("[22] lock/unlock and timestamp\n");
  {
    char lbuf[256];
    uint8_t hb[2] = {0x01, 0x02};
    log_cfg_t cfg = {
        .buffer = lbuf,
        .buffer_size = sizeof(lbuf),
        .put = MID_LOG_Put,
        .level = LOG_LEVEL_ERROR,
        .lock = test_lock,
        .unlock = test_unlock,
        .time = test_time,
    };
    g_lock_calls = 0;
    g_unlock_calls = 0;
    log_init(&cfg);

    reset_out();
    LOG_ERR("ts");
    check_contains("[12345] ");
    check_contains("ts");

    reset_out();
    log_write_hex(LOG_LEVEL_ERROR, hb, 2, NULL);
    check_not_contains("[12345]");

    if (g_lock_calls != 2 || g_unlock_calls != 2) {
      printf("  FAIL: lock/unlock not called (lock=%d unlock=%d)\n",
             g_lock_calls, g_unlock_calls);
      g_fail++;
    } else {
      printf("  OK:   lock/unlock called x2\n");
    }
  }
  init_log(log_buf, sizeof(log_buf), MID_LOG_Put);

  /* 23. 超长消息：截断带 "..."，颜色复位 + 换行不被丢弃 */
  printf("[23] long message truncation\n");
  {
    char tbuf[128];
    char longmsg[256];
    memset(longmsg, 'A', sizeof(longmsg));
    longmsg[sizeof(longmsg) - 1] = '\0';
    memcpy(longmsg + 200, "TAILMARK", 8); /* 尾部标记，超长应被截断丢弃 */
    init_log(tbuf, sizeof(tbuf), MID_LOG_Put);
    log_set_level(LOG_LEVEL_ERROR);
    reset_out();
    LOG_ERR("long=%s", longmsg);
    check_contains("...");
    check_contains("\x1B[0m\r\n");
    check_not_contains("TAILMARK");
  }
  init_log(log_buf, sizeof(log_buf), MID_LOG_Put);

  demo();

  if (g_fail == 0) {
    printf("\nALL TESTS PASSED\n");
    return 0;
  }
  printf("\n%d TEST(S) FAILED\n", g_fail);
  return 1;
}
