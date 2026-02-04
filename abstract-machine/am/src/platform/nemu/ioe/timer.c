#include <am.h>
#include <nemu.h>
#include <stdio.h>

static uint64_t start_us = 0; //修补timer_uptime

void __am_timer_init() {
  uint32_t lo = inl(RTC_ADDR);
  uint32_t hi = inl(RTC_ADDR + 4);
  start_us = ((uint64_t)hi << 32) | lo;
}

void __am_timer_uptime(AM_TIMER_UPTIME_T *uptime) {
  //uptime->us = 0;
  uint32_t lo = inl(RTC_ADDR);    //获取RTC的低32位
  uint32_t hi = inl(RTC_ADDR + 4); //获取RTC的高32位

  uint64_t current = ((uint64_t)hi << 32) | lo;
  uptime->us = current - start_us;
  // uptime->us = ((uint64_t)hi << 32) | lo;
  //printf("RTC: hi=%u lo=%u\n", hi, lo);      //debug
}

void __am_timer_rtc(AM_TIMER_RTC_T *rtc) {
  rtc->second = 0;
  rtc->minute = 0;
  rtc->hour   = 0;
  rtc->day    = 0;
  rtc->month  = 0;
  rtc->year   = 1900;
}
