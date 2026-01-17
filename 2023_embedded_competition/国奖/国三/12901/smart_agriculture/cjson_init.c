#include <stdint.h>
#include <cJSON.h>
#include <hi_mem.h>

static void *CJsonMalloc(size_t sz)
{
    return hi_malloc(0, sz);
}

static void CJsonFree(hi_void *p)
{
    hi_free(0, p);
}

void CJsonInit(void)
{
    cJSON_Hooks hooks;
    hooks.malloc_fn = CJsonMalloc;
    hooks.free_fn = CJsonFree;
    cJSON_InitHooks(&hooks);

    return;
}