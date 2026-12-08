/*************************************************************************************
**                 _              _     _          _   _
**                | |            | |   | |        | | | |
**   ___ _ __ ___ | |__   ___  __| | __| | ___  __| | | | ___   __ _
**  / _ \ '_ ` _ \| '_ \ / _ \/ _` |/ _` |/ _ \/ _` | | |/ _ \ / _` |
** |  __/ | | | | | |_) |  __/ (_| | (_| |  __/ (_| | | | (_) | (_| |
**  \___|_| |_| |_|_.__/ \___|\__,_|\__,_|\___|\__,_| |_|\___/ \__, |
**                                                ______        __/ |
**                                               |______|      |___/
**
** Copyright (c) 2017 G.D gaodongzi@126.com
** Contact: https://github.com/to9
**
** This file is part of the log library.
**
** MIT License
** Permission is hereby granted, free of charge, to any person obtaining a copy
** of this software and associated documentation files (the "Software"), to deal
** in the Software without restriction, including without limitation the rights
** to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
** copies of the Software, and to permit persons to whom the Software is
** furnished to do so, subject to the following conditions:
**
** The above copyright notice and this permission notice shall be included in all
** copies or substantial portions of the Software.
**
** THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
** IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
** FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
** AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
** LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
** OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
** SOFTWARE.
**
**
*************************************************************************************/

#ifndef LOG_H
#define LOG_H

#include "log_cfg.h"

#include <stdarg.h>
#include <stddef.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

// software version number
#define LOG_VERSION "2.0.0"

// 定义日志等级：用预处理宏（而非枚举），便于在 #if 中做编译期裁剪
#define LOG_LEVEL_CLOSE 0
#define LOG_LEVEL_ASSERT 1
#define LOG_LEVEL_ERROR 2
#define LOG_LEVEL_WARNING 3
#define LOG_LEVEL_INFO 4
#define LOG_LEVEL_DEBUG 5
#define LOG_LEVEL_VERBOSE 6

typedef int LogLevel;

// 编译期等级裁剪：编译期过滤高于 LOG_ACTIVE_LEVEL 的日志，减小体积。
// 值越大越详细；设为某等级后，高于该等级的宏退化为空语句。
#ifndef LOG_ACTIVE_LEVEL
#define LOG_ACTIVE_LEVEL LOG_LEVEL_VERBOSE
#endif

// 分支预测提示：把常见路径放 if 条件，帮助 CPU 分支预测
#if defined(__GNUC__) || defined(__clang__)
#define LOG_LIKELY(x) __builtin_expect(!!(x), 1)
#define LOG_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#define LOG_LIKELY(x) (x)
#define LOG_UNLIKELY(x) (x)
#endif

// 输出回调：把 data[0..len) 交给 UART/DMA/RTT 等后端
typedef void (*log_put_fn)(const char *data, size_t len);

// 格式化函数：默认 vsnprintf，可用 LOG_VSNPRINTF 覆盖为轻量实现
typedef int (*log_vsnprintf_fn)(char *buf, size_t size, const char *fmt, va_list ap);

typedef void (*log_lock_fn)(void);
typedef void (*log_unlock_fn)(void);
typedef unsigned long (*log_time_fn)(void);  // 通常返回 ms

// 集中配置
typedef struct {
  char *buffer;       // 工作缓冲（RAM 常驻，用户提供）
  size_t buffer_size; // 缓冲字节数
  log_put_fn put;     // 输出回调，NULL = 丢弃输出
  LogLevel level;     // 初始等级，默认 LOG_LEVEL_VERBOSE
  log_lock_fn lock;     // NULL = 不加锁
  log_unlock_fn unlock; // NULL = 不解锁
  log_time_fn time;     // NULL = 不输出时间戳  
} log_cfg_t;

void log_init(const log_cfg_t *cfg);
void log_set_level(LogLevel level);
LogLevel log_get_level(void);

#ifndef LOG_DISABLE
// 核心写入：按等级判断 + 拼 tag/文件/行号 + 格式化 + 输出
void log_write(LogLevel level, const char *tag, const char *color,
               const char *file, const char *func, int line,
               const char *fmt, ...);
// 核心 hex 输出
void log_write_hex(LogLevel level, const void *data, size_t len,
                   const char *color);

// font color
#define LOG_COLOR_NORMAL "\x1B[0m"
#define LOG_COLOR_BLACK "\x1B[30m"
#define LOG_COLOR_RED "\x1B[31m"
#define LOG_COLOR_GREEN "\x1B[32m"
#define LOG_COLOR_YELLOW "\x1B[33m"
#define LOG_COLOR_BLUE "\x1B[34m"
#define LOG_COLOR_MAGENTA "\x1B[35m"
#define LOG_COLOR_CYAN "\x1B[36m"
#define LOG_COLOR_WHITE "\x1B[37m"
#define LOG_COLOR_LIGHT_BLACK "\x1B[90m"
#define LOG_COLOR_LIGHT_RED "\x1B[91m"
#define LOG_COLOR_LIGHT_GREEN "\x1B[92m"
#define LOG_COLOR_LIGHT_YELLOW "\x1B[93m"
#define LOG_COLOR_LIGHT_BLUE "\x1B[94m"
#define LOG_COLOR_LIGHT_MAGENTA "\x1B[95m"
#define LOG_COLOR_LIGHT_CYAN "\x1B[96m"
#define LOG_COLOR_LIGHT_WHITE "\x1B[97m"

// background color
#define LOG_COLOR_BACKGROUND_BLACK "\x1B[40m"
#define LOG_COLOR_BACKGROUND_RED "\x1B[41m"
#define LOG_COLOR_BACKGROUND_GREEN "\x1B[42m"
#define LOG_COLOR_BACKGROUND_YELLOW "\x1B[43m"
#define LOG_COLOR_BACKGROUND_BLUE "\x1B[44m"
#define LOG_COLOR_BACKGROUND_MAGENTA "\x1B[45m"
#define LOG_COLOR_BACKGROUND_CYAN "\x1B[46m"
#define LOG_COLOR_BACKGROUND_WHITE "\x1B[47m"
#define LOG_COLOR_BACKGROUND_LIGHT_BLACK "\x1B[100m"
#define LOG_COLOR_BACKGROUND_LIGHT_RED "\x1B[101m"
#define LOG_COLOR_BACKGROUND_LIGHT_GREEN "\x1B[102m"
#define LOG_COLOR_BACKGROUND_LIGHT_YELLOW "\x1B[103m"
#define LOG_COLOR_BACKGROUND_LIGHT_BLUE "\x1B[104m"
#define LOG_COLOR_BACKGROUND_LIGHT_MAGENTA "\x1B[105m"
#define LOG_COLOR_BACKGROUND_LIGHT_CYAN "\x1B[106m"
#define LOG_COLOR_BACKGROUND_LIGHT_WHITE "\x1B[107m"

// 日志标签名字
#ifdef LOG_TAGS_ENABLE
#define LOG_TAG_ASS "[ASS] "
#define LOG_TAG_ERR "[ERR] "
#define LOG_TAG_WRN "[WRN] "
#define LOG_TAG_INF "[INF] "
#define LOG_TAG_DBG "[DBG] "
#define LOG_TAG_VBS "[VBS] "
#else
#define LOG_TAG_ASS ""
#define LOG_TAG_ERR ""
#define LOG_TAG_WRN ""
#define LOG_TAG_INF ""
#define LOG_TAG_DBG ""
#define LOG_TAG_VBS ""
#endif

// 日志标签颜色
#ifndef LOG_ASS_COLOR
#define LOG_TAG_ASS_COLOR LOG_COLOR_LIGHT_MAGENTA
#else
#define LOG_TAG_ASS_COLOR LOG_ASS_COLOR
#endif

#ifndef LOG_ERR_COLOR
#define LOG_TAG_ERR_COLOR LOG_COLOR_LIGHT_RED
#else
#define LOG_TAG_ERR_COLOR LOG_ERR_COLOR
#endif

#ifndef LOG_WRN_COLOR
#define LOG_TAG_WRN_COLOR LOG_COLOR_LIGHT_YELLOW
#else
#define LOG_TAG_WRN_COLOR LOG_WRN_COLOR
#endif

#ifndef LOG_INF_COLOR
#define LOG_TAG_INF_COLOR LOG_COLOR_LIGHT_BLUE
#else
#define LOG_TAG_INF_COLOR LOG_INF_COLOR
#endif

#ifndef LOG_DBG_COLOR
#define LOG_TAG_DBG_COLOR LOG_COLOR_LIGHT_GREEN
#else
#define LOG_TAG_DBG_COLOR LOG_DBG_COLOR
#endif

#ifndef LOG_VBS_COLOR
#define LOG_TAG_VBS_COLOR LOG_COLOR_LIGHT_CYAN
#else
#define LOG_TAG_VBS_COLOR LOG_VBS_COLOR
#endif

#ifndef LOG_ASS_HEX_COLOR
#define LOG_TAG_ASS_HEX_COLOR LOG_COLOR_LIGHT_MAGENTA
#else
#define LOG_TAG_ASS_HEX_COLOR LOG_ASS_HEX_COLOR
#endif

#ifndef LOG_ERR_HEX_COLOR
#define LOG_TAG_ERR_HEX_COLOR LOG_COLOR_LIGHT_RED
#else
#define LOG_TAG_ERR_HEX_COLOR LOG_ERR_HEX_COLOR
#endif

#ifndef LOG_WRN_HEX_COLOR
#define LOG_TAG_WRN_HEX_COLOR LOG_COLOR_LIGHT_YELLOW
#else
#define LOG_TAG_WRN_HEX_COLOR LOG_WRN_HEX_COLOR
#endif

#ifndef LOG_INF_HEX_COLOR
#define LOG_TAG_INF_HEX_COLOR LOG_COLOR_LIGHT_BLUE
#else
#define LOG_TAG_INF_HEX_COLOR LOG_INF_HEX_COLOR
#endif

#ifndef LOG_DBG_HEX_COLOR
#define LOG_TAG_DBG_HEX_COLOR LOG_COLOR_LIGHT_GREEN
#else
#define LOG_TAG_DBG_HEX_COLOR LOG_DBG_HEX_COLOR
#endif

#ifndef LOG_VBS_HEX_COLOR
#define LOG_TAG_VBS_HEX_COLOR LOG_COLOR_LIGHT_CYAN
#else
#define LOG_TAG_VBS_HEX_COLOR LOG_VBS_HEX_COLOR
#endif

// line ending type
#ifndef LOG_NEWLINE_ENABLE
#define LOG_NEWLINE_CHAR ""
#else
#ifndef LOG_NEWLINE
#define LOG_NEWLINE_CHAR "\r\n"
#else
#define LOG_NEWLINE_CHAR LOG_NEWLINE
#endif
#endif

// file name
#ifndef LOG_FILE_FULL_PATH
#ifndef LOG_STRCHR_SYS
extern char *strrchr_1(char *string, int ch);
#define _STRCHR_ strrchr_1
#else
#define _STRCHR_ strrchr
#endif
#define LOG_FILE_NAME                                                        \
  (_STRCHR_((char *)__FILE__, '/')    ? _STRCHR_((char *)__FILE__, '/') + 1  \
   : _STRCHR_((char *)__FILE__, '\\') ? _STRCHR_((char *)__FILE__, '\\') + 1 \
                                      : (char *)__FILE__)
#else
#define LOG_FILE_NAME __FILE__
#endif

// log color：关闭颜色时，颜色参数为空串，且不追加复位码
#ifdef LOG_COLOR_ENABLE
#define LOG_COLOR_USE(color) (color)
#else
#define LOG_COLOR_USE(color) ""
#endif

#if LOG_ACTIVE_LEVEL >= LOG_LEVEL_ASSERT
// ASSERT
#define LOG_ASS(EX, ...)                                                        \
  do {                                                                          \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ASSERT)) {                      \
      if (LOG_UNLIKELY(!(EX))) {                                                \
        log_write(LOG_LEVEL_ASSERT, LOG_TAG_ASS,                                \
                  LOG_COLOR_USE(LOG_TAG_ASS_COLOR),                             \
                  LOG_FILE_NAME, __func__, __LINE__,                            \
                  "assert: '" #EX "' failed.");                                 \
      }                                                                         \
    }                                                                           \
  } while (0)

#define LOG_ASS_MSG(EX, format, ...)                                            \
  do {                                                                          \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ASSERT)) {                      \
      if (LOG_UNLIKELY(!(EX))) {                                                \
        log_write(LOG_LEVEL_ASSERT, LOG_TAG_ASS,                                \
                  LOG_COLOR_USE(LOG_TAG_ASS_COLOR),                             \
                  LOG_FILE_NAME, __func__, __LINE__,                            \
                  "assert: '" #EX "' failed. => " format, ##__VA_ARGS__);       \
      }                                                                         \
    }                                                                           \
  } while (0)

#define LOG_ASS_HEX(EX, format, buff, len)                                      \
  do {                                                                          \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ASSERT)) {                      \
      if (LOG_UNLIKELY(!(EX))) {                                                \
        log_write(LOG_LEVEL_ASSERT, LOG_TAG_ASS,                                \
                  LOG_COLOR_USE(LOG_TAG_ASS_COLOR),                             \
                  LOG_FILE_NAME, __func__, __LINE__,                            \
                  "assert: '" #EX "' failed. => %s", (format));                 \
        log_write_hex(LOG_LEVEL_ASSERT, (buff), (len),                          \
                      LOG_COLOR_USE(LOG_TAG_ASS_HEX_COLOR));                    \
      }                                                                         \
    }                                                                           \
  } while (0)

// CHECK 断言族：比较/判空/字符串/浮点/下标，失败时打印实际值
#define LOG_ASS_CMP(op_str, op, a, b)                                          \
  do {                                                                         \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ASSERT)) {                     \
      if (LOG_UNLIKELY(!((a) op (b)))) {                                       \
        log_write(LOG_LEVEL_ASSERT, LOG_TAG_ASS,                               \
                  LOG_COLOR_USE(LOG_TAG_ASS_COLOR),                            \
                  LOG_FILE_NAME, __func__, __LINE__,                           \
                  "assert: '" #a " " op_str " " #b "' failed. (%lld vs %lld)", \
                  (long long)(a), (long long)(b));                             \
      }                                                                        \
    }                                                                          \
  } while (0)
#define LOG_ASS_EQ(a, b) LOG_ASS_CMP("==", ==, a, b)
#define LOG_ASS_NE(a, b) LOG_ASS_CMP("!=", !=, a, b)
#define LOG_ASS_LT(a, b) LOG_ASS_CMP("<",  <,  a, b)
#define LOG_ASS_LE(a, b) LOG_ASS_CMP("<=", <=, a, b)
#define LOG_ASS_GT(a, b) LOG_ASS_CMP(">",  >,  a, b)
#define LOG_ASS_GE(a, b) LOG_ASS_CMP(">=", >=, a, b)

#define LOG_ASS_NOTNULL(p)                                                      \
  do {                                                                          \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ASSERT)) {                      \
      if (LOG_UNLIKELY((p) == NULL)) {                                          \
        log_write(LOG_LEVEL_ASSERT, LOG_TAG_ASS,                                \
                  LOG_COLOR_USE(LOG_TAG_ASS_COLOR),                             \
                  LOG_FILE_NAME, __func__, __LINE__,                            \
                  "assert: '" #p "' must be non-NULL.");                        \
      }                                                                         \
    }                                                                           \
  } while (0)

#define LOG_ASS_STREQ(s1, s2)                                                   \
  do {                                                                          \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ASSERT)) {                      \
      if (LOG_UNLIKELY(strcmp((const char *)(s1), (const char *)(s2)) != 0)) {  \
        log_write(LOG_LEVEL_ASSERT, LOG_TAG_ASS,                                \
                  LOG_COLOR_USE(LOG_TAG_ASS_COLOR),                             \
                  LOG_FILE_NAME, __func__, __LINE__,                            \
                  "assert: '" #s1 " == " #s2 "' failed. (\"%s\" vs \"%s\")",    \
                  (const char *)(s1), (const char *)(s2));                      \
      }                                                                         \
    }                                                                           \
  } while (0)

#define LOG_ASS_STRNE(s1, s2)                                                   \
  do {                                                                          \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ASSERT)) {                      \
      if (LOG_UNLIKELY(strcmp((const char *)(s1), (const char *)(s2)) == 0)) {  \
        log_write(LOG_LEVEL_ASSERT, LOG_TAG_ASS,                                \
                  LOG_COLOR_USE(LOG_TAG_ASS_COLOR),                             \
                  LOG_FILE_NAME, __func__, __LINE__,                            \
                  "assert: '" #s1 " != " #s2 "' failed. (\"%s\" vs \"%s\")",    \
                  (const char *)(s1), (const char *)(s2));                      \
      }                                                                         \
    }                                                                           \
  } while (0)

#define LOG_ASS_NEAR(a, b, margin)                                              \
  do {                                                                          \
    double _la = (double)(a), _lb = (double)(b), _lm = (double)(margin);        \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ASSERT)) {                      \
      if (LOG_UNLIKELY(!(_la <= _lb + _lm && _la >= _lb - _lm))) {              \
        log_write(LOG_LEVEL_ASSERT, LOG_TAG_ASS,                                \
                  LOG_COLOR_USE(LOG_TAG_ASS_COLOR),                             \
                  LOG_FILE_NAME, __func__, __LINE__,                            \
                  "assert: '" #a " ~= " #b "' failed. (%g vs %g, margin %g)",   \
                  _la, _lb, _lm);                                               \
      }                                                                         \
    }                                                                           \
  } while (0)

#define LOG_ASS_INDEX(i, arr)                                                   \
  do {                                                                          \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ASSERT)) {                      \
      if (LOG_UNLIKELY(!((i) < (sizeof(arr) / sizeof((arr)[0]))))) {            \
        log_write(LOG_LEVEL_ASSERT, LOG_TAG_ASS,                                \
                  LOG_COLOR_USE(LOG_TAG_ASS_COLOR),                             \
                  LOG_FILE_NAME, __func__, __LINE__,                            \
                  "assert: '" #i "' out of range for '" #arr "'.");             \
      }                                                                         \
    }                                                                           \
  } while (0)

#define LOG_ASS_BOUND(b, arr)                                                   \
  do {                                                                          \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ASSERT)) {                      \
      if (LOG_UNLIKELY(!((b) <= (sizeof(arr) / sizeof((arr)[0]))))) {           \
        log_write(LOG_LEVEL_ASSERT, LOG_TAG_ASS,                                \
                  LOG_COLOR_USE(LOG_TAG_ASS_COLOR),                             \
                  LOG_FILE_NAME, __func__, __LINE__,                            \
                  "assert: '" #b "' exceeds bound of '" #arr "'.");             \
      }                                                                         \
    }                                                                           \
  } while (0)
#else
#define LOG_ASS(...)
#define LOG_ASS_MSG(...)
#define LOG_ASS_HEX(...)
#define LOG_ASS_EQ(...)
#define LOG_ASS_NE(...)
#define LOG_ASS_LT(...)
#define LOG_ASS_LE(...)
#define LOG_ASS_GT(...)
#define LOG_ASS_GE(...)
#define LOG_ASS_NOTNULL(...)
#define LOG_ASS_STREQ(...)
#define LOG_ASS_STRNE(...)
#define LOG_ASS_NEAR(...)
#define LOG_ASS_INDEX(...)
#define LOG_ASS_BOUND(...)
#endif

#if LOG_ACTIVE_LEVEL >= LOG_LEVEL_ERROR
// ERROR
#define LOG_ERR_TAG(tag, ...)                                                    \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ERROR)) {                        \
      log_write(LOG_LEVEL_ERROR, "[" #tag "] ",                                  \
                LOG_COLOR_USE(LOG_TAG_ERR_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, __VA_ARGS__);                 \
    }                                                                            \
  } while (0)
#define LOG_ERR(...)                                                             \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ERROR)) {                        \
      log_write(LOG_LEVEL_ERROR, LOG_TAG_ERR,                                    \
                LOG_COLOR_USE(LOG_TAG_ERR_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, __VA_ARGS__);                 \
    }                                                                            \
  } while (0)

#define LOG_ERR_HEX(msg, data, len)                                              \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_ERROR)) {                        \
      log_write(LOG_LEVEL_ERROR, LOG_TAG_ERR,                                    \
                LOG_COLOR_USE(LOG_TAG_ERR_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, "%s", (msg));                 \
      log_write_hex(LOG_LEVEL_ERROR, (data), (len),                              \
                    LOG_COLOR_USE(LOG_TAG_ERR_HEX_COLOR));                       \
    }                                                                            \
  } while (0)

#define LOG_ERR_IF(condition, ...)                                               \
  do {                                                                           \
    if (condition) {                                                             \
      LOG_ERR(__VA_ARGS__);                                                      \
    }                                                                            \
  } while (0)

#define LOG_ERR_EVERY(n, ...)                                                    \
  do {                                                                           \
    static unsigned int _log_cnt = 0;                                            \
    if (++_log_cnt > (unsigned int)(n)) {                                        \
      _log_cnt -= (unsigned int)(n);                                             \
    }                                                                            \
    if (_log_cnt == 1u) {                                                        \
      LOG_ERR(__VA_ARGS__);                                                      \
    }                                                                            \
  } while (0)
#else
#define LOG_ERR(...)
#define LOG_ERR_TAG(...)
#define LOG_ERR_HEX(...)
#define LOG_ERR_IF(...)
#define LOG_ERR_EVERY(...)
#endif

#if LOG_ACTIVE_LEVEL >= LOG_LEVEL_WARNING
// WARNING
#define LOG_WRN_TAG(tag, ...)                                                    \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_WARNING)) {                      \
      log_write(LOG_LEVEL_WARNING, "[" #tag "] ",                                \
                LOG_COLOR_USE(LOG_TAG_WRN_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, __VA_ARGS__);                 \
    }                                                                            \
  } while (0)
#define LOG_WRN(...)                                                             \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_WARNING)) {                      \
      log_write(LOG_LEVEL_WARNING, LOG_TAG_WRN,                                  \
                LOG_COLOR_USE(LOG_TAG_WRN_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, __VA_ARGS__);                 \
    }                                                                            \
  } while (0)

#define LOG_WRN_HEX(msg, data, len)                                              \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_WARNING)) {                      \
      log_write(LOG_LEVEL_WARNING, LOG_TAG_WRN,                                  \
                LOG_COLOR_USE(LOG_TAG_WRN_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, "%s", (msg));                 \
      log_write_hex(LOG_LEVEL_WARNING, (data), (len),                            \
                    LOG_COLOR_USE(LOG_TAG_WRN_HEX_COLOR));                       \
    }                                                                            \
  } while (0)

#define LOG_WRN_IF(condition, ...)                                               \
  do {                                                                           \
    if (condition) {                                                             \
      LOG_WRN(__VA_ARGS__);                                                      \
    }                                                                            \
  } while (0)

#define LOG_WRN_EVERY(n, ...)                                                    \
  do {                                                                           \
    static unsigned int _log_cnt = 0;                                            \
    if (++_log_cnt > (unsigned int)(n)) {                                        \
      _log_cnt -= (unsigned int)(n);                                             \
    }                                                                            \
    if (_log_cnt == 1u) {                                                        \
      LOG_WRN(__VA_ARGS__);                                                      \
    }                                                                            \
  } while (0)
#else
#define LOG_WRN(...)
#define LOG_WRN_TAG(...)
#define LOG_WRN_HEX(...)
#define LOG_WRN_IF(...)
#define LOG_WRN_EVERY(...)
#endif

#if LOG_ACTIVE_LEVEL >= LOG_LEVEL_INFO
// INFO
#define LOG_INF_TAG(tag, ...)                                                    \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_INFO)) {                         \
      log_write(LOG_LEVEL_INFO, "[" #tag "] ",                                   \
                LOG_COLOR_USE(LOG_TAG_INF_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, __VA_ARGS__);                 \
    }                                                                            \
  } while (0)
#define LOG_INF(...)                                                             \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_INFO)) {                         \
      log_write(LOG_LEVEL_INFO, LOG_TAG_INF,                                     \
                LOG_COLOR_USE(LOG_TAG_INF_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, __VA_ARGS__);                 \
    }                                                                            \
  } while (0)

#define LOG_INF_HEX(msg, data, len)                                              \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_INFO)) {                         \
      log_write(LOG_LEVEL_INFO, LOG_TAG_INF,                                     \
                LOG_COLOR_USE(LOG_TAG_INF_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, "%s", (msg));                 \
      log_write_hex(LOG_LEVEL_INFO, (data), (len),                               \
                    LOG_COLOR_USE(LOG_TAG_INF_HEX_COLOR));                       \
    }                                                                            \
  } while (0)

#define LOG_INF_IF(condition, ...)                                               \
  do {                                                                           \
    if (condition) {                                                             \
      LOG_INF(__VA_ARGS__);                                                      \
    }                                                                            \
  } while (0)

#define LOG_INF_EVERY(n, ...)                                                    \
  do {                                                                           \
    static unsigned int _log_cnt = 0;                                            \
    if (++_log_cnt > (unsigned int)(n)) {                                        \
      _log_cnt -= (unsigned int)(n);                                             \
    }                                                                            \
    if (_log_cnt == 1u) {                                                        \
      LOG_INF(__VA_ARGS__);                                                      \
    }                                                                            \
  } while (0)
#else
#define LOG_INF(...)
#define LOG_INF_TAG(...)
#define LOG_INF_HEX(...)
#define LOG_INF_IF(...)
#define LOG_INF_EVERY(...)
#endif

#if LOG_ACTIVE_LEVEL >= LOG_LEVEL_DEBUG
// DEBUG
#define LOG_DBG_TAG(tag, ...)                                                    \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_DEBUG)) {                        \
      log_write(LOG_LEVEL_DEBUG, "[" #tag "] ",                                  \
                LOG_COLOR_USE(LOG_TAG_DBG_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, __VA_ARGS__);                 \
    }                                                                            \
  } while (0)
#define LOG_DBG(...)                                                             \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_DEBUG)) {                        \
      log_write(LOG_LEVEL_DEBUG, LOG_TAG_DBG,                                    \
                LOG_COLOR_USE(LOG_TAG_DBG_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, __VA_ARGS__);                 \
    }                                                                            \
  } while (0)

#define LOG_DBG_HEX(msg, data, len)                                              \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_DEBUG)) {                        \
      log_write(LOG_LEVEL_DEBUG, LOG_TAG_DBG,                                    \
                LOG_COLOR_USE(LOG_TAG_DBG_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, "%s", (msg));                 \
      log_write_hex(LOG_LEVEL_DEBUG, (data), (len),                              \
                    LOG_COLOR_USE(LOG_TAG_DBG_HEX_COLOR));                       \
    }                                                                            \
  } while (0)

#define LOG_DBG_IF(condition, ...)                                               \
  do {                                                                           \
    if (condition) {                                                             \
      LOG_DBG(__VA_ARGS__);                                                      \
    }                                                                            \
  } while (0)

#define LOG_DBG_EVERY(n, ...)                                                    \
  do {                                                                           \
    static unsigned int _log_cnt = 0;                                            \
    if (++_log_cnt > (unsigned int)(n)) {                                        \
      _log_cnt -= (unsigned int)(n);                                             \
    }                                                                            \
    if (_log_cnt == 1u) {                                                        \
      LOG_DBG(__VA_ARGS__);                                                      \
    }                                                                            \
  } while (0)
#else
#define LOG_DBG(...)
#define LOG_DBG_TAG(...)
#define LOG_DBG_HEX(...)
#define LOG_DBG_IF(...)
#define LOG_DBG_EVERY(...)
#endif

#if LOG_ACTIVE_LEVEL >= LOG_LEVEL_VERBOSE
// VERBOSE
#define LOG_VBS_TAG(tag, ...)                                                    \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_VERBOSE)) {                      \
      log_write(LOG_LEVEL_VERBOSE, "[" #tag "] ",                                \
                LOG_COLOR_USE(LOG_TAG_VBS_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, __VA_ARGS__);                 \
    }                                                                            \
  } while (0)
#define LOG_VBS(...)                                                             \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_VERBOSE)) {                      \
      log_write(LOG_LEVEL_VERBOSE, LOG_TAG_VBS,                                  \
                LOG_COLOR_USE(LOG_TAG_VBS_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, __VA_ARGS__);                 \
    }                                                                            \
  } while (0)

#define LOG_VBS_HEX(msg, data, len)                                              \
  do {                                                                           \
    if (LOG_LIKELY(log_get_level() >= LOG_LEVEL_VERBOSE)) {                      \
      log_write(LOG_LEVEL_VERBOSE, LOG_TAG_VBS,                                  \
                LOG_COLOR_USE(LOG_TAG_VBS_COLOR),                                \
                LOG_FILE_NAME, __func__, __LINE__, "%s", (msg));                 \
      log_write_hex(LOG_LEVEL_VERBOSE, (data), (len),                            \
                    LOG_COLOR_USE(LOG_TAG_VBS_HEX_COLOR));                       \
    }                                                                            \
  } while (0)

#define LOG_VBS_IF(condition, ...)                                               \
  do {                                                                           \
    if (condition) {                                                             \
      LOG_VBS(__VA_ARGS__);                                                      \
    }                                                                            \
  } while (0)

#define LOG_VBS_EVERY(n, ...)                                                    \
  do {                                                                           \
    static unsigned int _log_cnt = 0;                                            \
    if (++_log_cnt > (unsigned int)(n)) {                                        \
      _log_cnt -= (unsigned int)(n);                                             \
    }                                                                            \
    if (_log_cnt == 1u) {                                                        \
      LOG_VBS(__VA_ARGS__);                                                      \
    }                                                                            \
  } while (0)
#else
#define LOG_VBS(...)
#define LOG_VBS_TAG(...)
#define LOG_VBS_HEX(...)
#define LOG_VBS_IF(...)
#define LOG_VBS_EVERY(...)
#endif

#else  // LOG_DISABLE

#define LOG_ASS(...)
#define LOG_ASS_MSG(...)
#define LOG_ASS_HEX(...)
#define LOG_ASS_EQ(...)
#define LOG_ASS_NE(...)
#define LOG_ASS_LT(...)
#define LOG_ASS_LE(...)
#define LOG_ASS_GT(...)
#define LOG_ASS_GE(...)
#define LOG_ASS_NOTNULL(...)
#define LOG_ASS_STREQ(...)
#define LOG_ASS_STRNE(...)
#define LOG_ASS_NEAR(...)
#define LOG_ASS_INDEX(...)
#define LOG_ASS_BOUND(...)

#define LOG_ERR(...)
#define LOG_ERR_TAG(...)
#define LOG_ERR_HEX(...)
#define LOG_ERR_IF(...)
#define LOG_ERR_EVERY(...)

#define LOG_WRN(...)
#define LOG_WRN_TAG(...)
#define LOG_WRN_HEX(...)
#define LOG_WRN_IF(...)
#define LOG_WRN_EVERY(...)

#define LOG_INF(...)
#define LOG_INF_TAG(...)
#define LOG_INF_HEX(...)
#define LOG_INF_IF(...)
#define LOG_INF_EVERY(...)

#define LOG_DBG(...)
#define LOG_DBG_TAG(...)
#define LOG_DBG_HEX(...)
#define LOG_DBG_IF(...)
#define LOG_DBG_EVERY(...)

#define LOG_VBS(...)
#define LOG_VBS_TAG(...)
#define LOG_VBS_HEX(...)
#define LOG_VBS_IF(...)
#define LOG_VBS_EVERY(...)

#endif  // LOG_DISABLE

#ifdef __cplusplus
}
#endif

#endif  // LOG_H
