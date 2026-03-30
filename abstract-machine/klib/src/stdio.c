#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>

#include <stdint.h>
#include <stdbool.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)


// 打印无符号整数（支持10进制/16进制，大小写）
static int print_uint32(uint32_t val, int base, bool uppercase) {
    char buf[16];
    int idx = 0;
    static const char *lo = "0123456789abcdef";
    static const char *up = "0123456789ABCDEF";
    const char *digits = uppercase ? up : lo;

    if (val == 0) {
        putch('0');
        return 1;
    }
    while (val) {
        buf[idx++] = digits[val % base];
        val /= base;
    }
    int cnt = idx;
    while (idx--) putch(buf[idx]);
    return cnt;
}

// 打印有符号整数
static int print_int32(int val) {
    int count = 0;
    uint32_t uval;
    if (val < 0) {
        putch('-');
        count++;
        // 这样写即使val为-2147483648也不会溢出
        uval = (uint32_t)(-(int64_t)val); 
    } else {
        uval = (uint32_t)val;
    }
    return count + print_uint32(uval, 10, false);
}


int printf(const char *fmt, ...) {
  //panic("Not implemented");
    va_list ap;
    va_start(ap, fmt);
    int total = 0;
    while (*fmt) {
        if (*fmt != '%') {
            putch(*fmt++);
            total++;
            continue;
        }
        fmt++; // 跳过 '%'
        if (*fmt == '%') { // 支持 %%
            putch('%');
            total++;
            fmt++;
            continue;
        }
        switch (*fmt) {
            case 'd': {
                int v = va_arg(ap, int);
                total += print_int32(v);
                break;
            }
            case 'u': {
                unsigned int v = va_arg(ap, unsigned int);
                total += print_uint32(v, 10, false);
                break;
            }
            case 'x': {
                unsigned int v = va_arg(ap, unsigned int);
                total += print_uint32(v, 16, false);
                break;
            }
            case 'X': {
                unsigned int v = va_arg(ap, unsigned int);
                total += print_uint32(v, 16, true);
                break;
            }
            case 'c': {
                char ch = (char)va_arg(ap, int);
                putch(ch);
                total++;
                break;
            }
            case 's': {
                // const char *s = va_arg(ap, const char *);
                // while (s && *s) { putch(*s++); total++; }
                // break;
              const char *s = va_arg(ap, const char *);
              if (!s) s = "(null)";
              while (*s) { putch(*s++); total++; }
              break;
            }
            default: // 未知格式，直接输出
                putch('%'); putch(*fmt); total += 2;
                break;
        }
        fmt++;
    }
    va_end(ap);
    return total;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  panic("Not implemented");
}

//使用的宏
/* va_list ap; 
   va_start(ap, fmt); ap初始化
   va_arg(ap, 类型)  取下一个参数
   va_end(ap)   清理
*/
//把int转为字符串
// static char *int2str(char *buf, int value) {
//   char tmp[12];
//   int pos = 0;
//   int neg = 0;

//   if (value < 0) {
//     neg = 1;
//     value = -value;
//   }

//   do {
//     tmp[pos++] = (value % 10) + '0';
//     value /= 10;
//   } while (value);

//   if (neg) {
//     tmp[pos++] = '-';
//   }

//   for (int i = pos - 1; i >= 0; i--) {
//     *buf++ = tmp[i];
//   }
//   *buf = '\0';
//   return buf;
// }
static char *int2str_fmt(char *buf, int value, int width, int precision, int zero_padding, int minus, int plus) {
  char tmp[24];
  int pos = 0;
  int neg = value < 0 ? 1 : 0;
  unsigned int uvalue = neg ? -value : value;

  // 数字部分
  do {
    tmp[pos++] = (uvalue % 10) + '0';
    uvalue /= 10;
  } while (uvalue);

  // 精度补零
  int num_digits = pos;
  if (precision >= 0 && precision > num_digits) {
    while (pos < precision) tmp[pos++] = '0';
  }
  int real_num_len = pos;
  int need_sign = neg || plus;
  int padlen = width > (real_num_len + need_sign) ? width - (real_num_len + need_sign) : 0;
  int idx = 0;

  if (!minus) {
    // **只有没有精度时0才生效**
    if (zero_padding && precision < 0) {
      if (neg) buf[idx++] = '-';
      else if (plus) buf[idx++] = '+';
      while (padlen--) buf[idx++] = '0';
    } else {
      while (padlen--) buf[idx++] = ' ';
      if (neg) buf[idx++] = '-';
      else if (plus) buf[idx++] = '+';
    }
  } else {
    if (neg) buf[idx++] = '-';
    else if (plus) buf[idx++] = '+';
  }

  for (int i = real_num_len - 1; i >= 0; i--) buf[idx++] = tmp[i];
  if (minus) while (padlen--) buf[idx++] = ' ';
  buf[idx] = '\0';
  return buf + idx;
}

// static char *uint2str(char *buf, unsigned int value) {
//   char tmp[11]; // 最大10位数+1
//   int pos = 0;
//   do {
//     tmp[pos++] = (value % 10) + '0';
//     value /= 10;
//   } while(value);
//   for(int i = pos - 1; i >= 0; i--) {
//     *buf++ = tmp[i];
//   }
//   *buf = '\0';
//   return buf;
// }
static char *uint2str_fmt(char *buf, unsigned int value, int width, int precision, int zero_padding, int minus) {
  char tmp[24];
  int pos = 0;
  do {
    tmp[pos++] = (value % 10) + '0';
    value /= 10;
  } while (value);
  while (pos < precision) tmp[pos++] = '0';
  int padlen = width > pos ? width - pos : 0;
  int start = 0;
  if (!minus) {
    char pad = zero_padding ? '0' : ' ';
    while (padlen--) buf[start++] = pad;
  }
  for (int i = pos - 1; i >= 0; i--) buf[start++] = tmp[i];
  if (minus) {
    while (padlen--) buf[start++] = ' ';
  }
  buf[start] = '\0';
  return buf + start;
}

// int sprintf(char *out, const char *fmt, ...) {
//   //  panic("Not implemented");
//   va_list ap;
//   va_start(ap, fmt);

//   char *p = out;
//   const char *cur = fmt;

//   while (*cur) {
//     if (*cur == '%') {
//       cur++;
//       if (*cur == 'd') {
//         int value = va_arg(ap, int);
//         p = int2str(p, value);
//         cur++;
//       } else if (*cur == 's') {
//         const char *str = va_arg(ap, const char *);
//         while (*str) {
//           *p++ = *str++;
//         }
//         cur++;
//       } else if (*cur == 'u') {
//         unsigned int value = va_arg(ap, unsigned int);
//         p = uint2str(p, value);
//         cur++;
//       } else if (*cur == '%') {
//         *p++ = '%';
//         cur++;
//       } else { //其他情况先输出原符号
//         *p++ = *cur;
//         cur++;
//       }
//     } else { 
//       *p++ = *cur++;
//     }
//   }
//   *p = '\0';
//   va_end(ap);
//   return p - out;
// }

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  
  char *p = out;
  const char *cur = fmt;

  while (*cur) {
    if (*cur == '%') {
      cur++;
      // 解析所有可能的��志
      int width = 0, precision = -1, zero_padding = 0, minus = 0, plus = 0;
      while (1) {
        if (*cur == '0') { zero_padding = 1; cur++; continue; }
        if (*cur == '-') { minus = 1; cur++; continue; }
        if (*cur == '+') { plus = 1; cur++; continue; }
        break;
      }
      // 宽度
      while (*cur >= '0' && *cur <= '9') {
        width = width * 10 + (*cur - '0');
        cur++;
      }
      // 精度
      if (*cur == '.') {
        cur++;
        precision = 0;
        while (*cur >= '0' && *cur <= '9') {
          precision = precision * 10 + (*cur - '0');
          cur++;
        }
      }
      // 类型分支
      if (*cur == 'd') {
        int value = va_arg(ap, int);
        char numbuf[32];
        int2str_fmt(numbuf, value, width, precision, zero_padding, minus, plus);
        for (char *t = numbuf; *t; t++) *p++ = *t;
        cur++;
      } else if (*cur == 'u') {
        unsigned int value = va_arg(ap, unsigned int);
        char numbuf[32];
        uint2str_fmt(numbuf, value, width, precision, zero_padding, minus);
        for (char *t = numbuf; *t; t++) *p++ = *t;
        cur++;
      } 
      // else if (*cur == 's') {
      //   const char *str = va_arg(ap, const char *);
      //   int slen = strlen(str);
      //   if (precision >= 0 && precision < slen)
      //     slen = precision;
      //   int padlen = width > slen ? width - slen : 0;
      //   if (!minus) while (padlen--) *p++ = ' ';
      //   for (int i = 0; i < slen; i++) *p++ = str[i];
      //   if (minus) while (padlen--) *p++ = ' ';
      //   cur++;
      // } 
      else if (*cur == 's') {
        const char *str = va_arg(ap, const char *);
        if (!str) str = "(null)";
        int slen = strlen(str);
        if (precision >= 0 && precision < slen)
        slen = precision;
        int padlen = width > slen ? width - slen : 0;
        if (!minus) while (padlen--) *p++ = ' ';
        for (int i = 0; i < slen; i++) *p++ = str[i];
        if (minus) while (padlen--) *p++ = ' ';
        cur++;
      }
      else if (*cur == '%') {
        *p++ = '%'; cur++;
      } else {
        *p++ = *cur; cur++;
      }
    } else {
      *p++ = *cur++;
    }
  }
  *p = '\0';
  va_end(ap);
  return p - out;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  panic("Not implemented");
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  panic("Not implemented");
}

#endif
