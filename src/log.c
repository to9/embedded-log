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

#include "log.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#ifndef LOG_VSNPRINTF
#define LOG_VSNPRINTF vsnprintf
#endif

#ifdef __cplusplus
extern "C" {
#endif

static char *g_buffer = ((void *)0);
static size_t g_buffer_size = 0;
static log_put_fn g_put = ((void *)0);
static LogLevel g_level = LOG_LEVEL_VERBOSE;
static log_lock_fn g_lock = ((void *)0);
static log_unlock_fn g_unlock = ((void *)0);
static log_time_fn g_time = ((void *)0);

void log_init(const log_cfg_t *cfg) {
  if (cfg == NULL) {
    return;
  }
  g_buffer = cfg->buffer;
  g_buffer_size = cfg->buffer_size;
  g_put = cfg->put;
  g_level = cfg->level;
  g_lock = cfg->lock;
  g_unlock = cfg->unlock;
  g_time = cfg->time;
}

void log_set_level(LogLevel level) { g_level = level; }
LogLevel log_get_level(void) { return g_level; }

#ifndef LOG_DISABLE

/* 向工作缓冲追加格式化内容，返回新的写入偏移。自动截断，避免越界。 */
static size_t log_vappend(char *buf, size_t size, size_t off,
                          const char *fmt, va_list ap) {
  int n;
  size_t written;

  if (off >= size) {
    return off;
  }
  n = (int)LOG_VSNPRINTF(buf + off, size - off, fmt, ap);
  if (n < 0) {
    return off;
  }
  written = (size_t)n;
  if (written > size - off - 1) {
    written = size - off - 1;
  }
  return off + written;
}

static size_t log_append(char *buf, size_t size, size_t off,
                         const char *fmt, ...) {
  va_list ap;
  size_t r;

  va_start(ap, fmt);
  r = log_vappend(buf, size, off, fmt, ap);
  va_end(ap);
  return r;
}

void log_write(LogLevel level, const char *tag, const char *color,
               const char *file, const char *func, int line,
               const char *fmt, ...) {
  size_t off = 0;
  va_list ap;
  size_t trailer_need = 0; /* 颜色复位 + 换行 所需空间 */
  size_t msg_limit;        /* 用户消息可写的最大偏移 */
  int truncated = 0;

  if (g_level < level) {
    return;
  }
  if ((g_buffer == NULL) || (g_buffer_size == 0)) {
    return;
  }

  if (g_lock != NULL) {
    g_lock();
  }

  /* 1. 可选时间戳（放在颜色之前，不参与着色） */
  if (g_time != NULL) {
    off = log_append(g_buffer, g_buffer_size, off, "[%lu] ", g_time());
  }

  /* 2. 颜色前缀 */
  off = log_append(g_buffer, g_buffer_size, off, "%s", color ? color : "");

  /* 3. tag + 文件(行) + 函数 */
  off = log_append(g_buffer, g_buffer_size, off, "%s%s(%d) %s: ",
                   tag ? tag : "", file ? file : "", line,
                   func ? func : "");

  /* 4. 计算尾部必须保留的空间（颜色复位 + 换行） */
  if (color != NULL && color[0] != '\0') {
    trailer_need += strlen(LOG_COLOR_NORMAL);
  }
  trailer_need += strlen(LOG_NEWLINE_CHAR);

  /* 5. 给用户消息留空间：预留尾部 + 3 字节 "..." 截断标记 */
  if (g_buffer_size > trailer_need + 3) {
    msg_limit = g_buffer_size - trailer_need - 3;
  } else {
    msg_limit = g_buffer_size; /* 极小缓冲：退化，无法保证尾部 */
  }

  /* 6. 写用户消息（限制在 msg_limit 内，并检测是否截断） */
  {
    size_t avail = (off < msg_limit) ? (msg_limit - off) : 0;
    if (avail > 0) {
      int n;
      va_start(ap, fmt);
      n = (int)LOG_VSNPRINTF(g_buffer + off, avail, fmt, ap);
      va_end(ap);
      if (n < 0) {
        /* 格式化失败，off 保持不变 */
      } else if ((size_t)n >= avail) {
        truncated = 1;
        off += avail - 1; /* vsnprintf 已写 avail-1 个有效字符 + '\0' */
      } else {
        off += (size_t)n;
      }
    } else {
      truncated = 1;
    }
  }

  /* 7. 截断时追加 "..."（仅在已预留尾部空间的前提下） */
  if (truncated && (g_buffer_size > trailer_need + 3) &&
      (off + 3 <= g_buffer_size - trailer_need)) {
    off = log_append(g_buffer, g_buffer_size, off, "...");
  }

  /* 8. 强制写颜色复位（优先保证，避免终端颜色残留） */
  if (color != NULL && color[0] != '\0') {
    off = log_append(g_buffer, g_buffer_size, off, "%s", LOG_COLOR_NORMAL);
  }

  /* 9. 强制写换行 */
  off = log_append(g_buffer, g_buffer_size, off, "%s", LOG_NEWLINE_CHAR);

  if (g_put != NULL) {
    g_put(g_buffer, off);
  }

  if (g_unlock != NULL) {
    g_unlock();
  }
}

char *strrchr_1(char *string, int ch) {
  char *start = string;
  while (*string++)
    ;
  while (--string != start && *string != ch)
    ;
  if (*string == ch) return (string);
  return (NULL);
}

/* log_write_hex 每行缓冲大小，由各固定段累加得出，避免使用魔数：
 * 颜色前缀 + 地址(4) + 分隔空格(2) + 16 字节 hex(16*3) + 分隔空格(2)
 * + ASCII 列(16) + 颜色复位(4) + 换行(2) */
#define LOG_HEX_COLOR_MAX 16 /* 允许的最长颜色前缀（字节），超出部分将被截断 */
#define LOG_HEX_LINE_SIZE \
  (LOG_HEX_COLOR_MAX + 4 + 2 + (16 * 3) + 2 + 16 + 4 + 2)

void log_write_hex(LogLevel level, const void *data, size_t len,
                   const char *color) {
  static const char hex[] = "0123456789abcdef";
  const unsigned char *buff = (const unsigned char *)data;
  size_t i, j;
  char str[16];
  char str_val[LOG_HEX_LINE_SIZE];
  unsigned int index;
  unsigned int str_index;
  size_t cnt;

  if (g_level < level) {
    return;
  }
  if ((buff == NULL) || (len == 0)) {
    return;
  }

  if (g_lock != NULL) {
    g_lock();
  }

  cnt = (len % 16) ? (len / 16 + 1) : (len / 16);

  for (i = 0; i < cnt; i++) {
    index = 0;
    str_index = 0;
    if (color != NULL) {
      size_t color_len = strlen(color);
      if (color_len > LOG_HEX_COLOR_MAX) {
        color_len = LOG_HEX_COLOR_MAX; /* 截断超长颜色，防止越界 */
      }
      memcpy(&str_val[index], color, color_len);
      index += (unsigned int)color_len;
    }
    str_val[index++] = hex[((i << 4) & 0xf000) >> 12];
    str_val[index++] = hex[((i << 4) & 0xf00) >> 8];
    str_val[index++] = hex[((i << 4) & 0xf0) >> 4];
    str_val[index++] = hex[(i << 4) & 0xf];
    str_val[index++] = ' ';
    str_val[index++] = ' ';

    for (j = 0; j < 16; j++) {
      size_t pos = j + (i << 4);
      if (pos < len) {
        str_val[index++] = hex[(buff[pos] & 0xf0) >> 4];
        str_val[index++] = hex[buff[pos] & 0xf];
        str_val[index++] = ' ';
        if ((buff[pos] >= 0x20) && (buff[pos] <= 0x7e)) {
          str[str_index++] = (char)buff[pos];
        } else {
          str[str_index++] = '.';
        }
      } else {
        str_val[index++] = ' ';
        str_val[index++] = ' ';
        str_val[index++] = ' ';
        str[str_index++] = ' ';
      }
    }
    str_val[index++] = ' ';
    str_val[index++] = ' ';
    memcpy(&str_val[index], str, str_index);
    index += str_index;
    if (color != NULL) {
      size_t n = strlen(LOG_COLOR_NORMAL);
      memcpy(&str_val[index], LOG_COLOR_NORMAL, n);
      index += (unsigned int)n;
    }
    str_val[index++] = '\r';
    str_val[index++] = '\n';

    if (g_put != NULL) {
      g_put(str_val, index);
    }
  }

  if (g_unlock != NULL) {
    g_unlock();
  }
}

#endif  // LOG_DISABLE

#ifdef __cplusplus
}
#endif
