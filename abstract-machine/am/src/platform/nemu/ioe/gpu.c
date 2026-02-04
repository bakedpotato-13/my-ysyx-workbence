#include <am.h>
#include <nemu.h>

#define SYNC_ADDR (VGACTL_ADDR + 4)

void __am_gpu_init() {
  // AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);
  // int w = cfg.width;
  // int h = cfg.height;
  // uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
  // for (int i = 0; i < w * h; i++) fb[i] = i;
  // outl(SYNC_ADDR, 1);
}

void __am_gpu_config(AM_GPU_CONFIG_T *cfg) {
  // *cfg = (AM_GPU_CONFIG_T) {
  //   .present = true, .has_accel = false,
  //   .width = 0, .height = 0,
  //   .vmemsz = 0
  // };
  uint32_t info = inl(VGACTL_ADDR);
  cfg->present = true;
  cfg->has_accel = false;
  cfg->width = (info >> 16) & 0xffff;
  cfg->height = info & 0xffff;
  cfg->vmemsz = cfg->width * cfg->height * sizeof(uint32_t);
}

void __am_gpu_fbdraw(AM_GPU_FBDRAW_T *ctl) {
  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);
  uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
  int screen_w = cfg.width;

  if(ctl->pixels) {
    for(int j = 0; j < ctl->h; j++) {    //行
       for(int i = 0; i < ctl->w; i++) {  //列
        int px = ((uint32_t*)ctl->pixels)[j * ctl->w + i];
        int fb_off = (ctl->y + j) * screen_w + (ctl->x + i);
        fb[fb_off] = px;
       }
    }
  }
  if (ctl->sync) {
    outl(SYNC_ADDR, 1);
  }
}

void __am_gpu_status(AM_GPU_STATUS_T *status) {
  status->ready = true;
}
