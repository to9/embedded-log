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

#ifndef LOG_CFG_H
#define LOG_CFG_H

/* 编译期配置，均可用 -D 覆盖 */

// 关闭所有日志
// #define LOG_DISABLE

// 编译期等级裁剪：高于该等级的宏编译为空（值越大越详细），默认 VERBOSE
// #define LOG_ACTIVE_LEVEL LOG_LEVEL_WARNING

// 输出文件全路径（不定义则只输出文件名）
#define LOG_FILE_FULL_PATH

// 用系统 strrchr 取文件名（不定义则用库内置实现）
// #define LOG_STRCHR_SYS

// 行尾追加换行
#define LOG_NEWLINE_ENABLE
#define LOG_NEWLINE "\r\n"

// 等级标签前缀 [INF]/[ERR]
#define LOG_TAGS_ENABLE

// 彩色输出
#define LOG_COLOR_ENABLE

// 按等级自定义文本颜色
// #define LOG_ASS_COLOR "\x1B[95m"   // 亮品红
// #define LOG_ERR_COLOR "\x1B[91m"   // 亮红
// #define LOG_WRN_COLOR "\x1B[93m"   // 亮黄
// #define LOG_INF_COLOR "\x1B[94m"   // 亮蓝
// #define LOG_DBG_COLOR "\x1B[92m"   // 亮绿
// #define LOG_VBS_COLOR "\x1B[96m"   // 亮青

// 按等级自定义 hex 输出颜色
// #define LOG_ASS_HEX_COLOR "\x1B[95m"
// #define LOG_ERR_HEX_COLOR "\x1B[91m"
// #define LOG_WRN_HEX_COLOR "\x1B[93m"
// #define LOG_INF_HEX_COLOR "\x1B[94m"
// #define LOG_DBG_HEX_COLOR "\x1B[92m"
// #define LOG_VBS_HEX_COLOR "\x1B[96m"

// 自定义格式化函数（默认 vsnprintf，支持 float/double）
// #define LOG_VSNPRINTF tiny_vsnprintf

#endif  // LOG_CFG_H
