#if defined(__APPLE__)
  #define SOKOL_METAL
#elif defined(_WIN32) && !defined(__MINGW32__)
  #define SOKOL_D3D11
#else
  #define SOKOL_GLCORE
#endif

#define SOKOL_IMPL
#include "sokol_app.h"
#include "sokol_gfx.h"
#include "sokol_glue.h"
#include "sokol_log.h"
