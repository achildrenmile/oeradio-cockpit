// LVGL allocator (CONFIG_LV_USE_CUSTOM_MALLOC): widgets and buffers live in PSRAM,
// internal RAM stays free for Wi-Fi, TLS and DMA.
#include "esp_heap_caps.h"
#include "lvgl.h"

#define CAPS (MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)

void lv_mem_init(void)
{
}

void lv_mem_deinit(void)
{
}

void *lv_malloc_core(size_t size)
{
    return heap_caps_malloc(size, CAPS);
}

void *lv_realloc_core(void *pointer, size_t size)
{
    return heap_caps_realloc(pointer, size, CAPS);
}

void lv_free_core(void *pointer)
{
    heap_caps_free(pointer);
}

void lv_mem_monitor_core(lv_mem_monitor_t *monitor)
{
}

lv_result_t lv_mem_test_core(void)
{
    return LV_RESULT_OK;
}
