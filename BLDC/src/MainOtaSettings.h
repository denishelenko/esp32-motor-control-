#pragma once
#if __has_include("../secrets.local.h")
#include "../secrets.local.h"
#elif __has_include("../../secrets.local.h")
#include "../../secrets.local.h"
#else
#error Create BLDC/secrets.local.h from BLDC/secrets.example.h
#endif

// The USB CLI name overrides a local default.
#ifdef BLDC_DEVICE_NAME_TOKEN
#undef BLDC_DEVICE_NAME
#define BLDC_STRINGIFY_IMPL(x) #x
#define BLDC_STRINGIFY(x) BLDC_STRINGIFY_IMPL(x)
#define BLDC_DEVICE_NAME BLDC_STRINGIFY(BLDC_DEVICE_NAME_TOKEN)
#elif !defined(BLDC_DEVICE_NAME)
#define BLDC_DEVICE_NAME ""
#endif
