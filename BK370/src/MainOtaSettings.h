#pragma once
#if __has_include("../../secrets.local.h")
#include "../../secrets.local.h"
#elif __has_include("secrets.local.h")
#include "secrets.local.h"
#else
#error Create secrets.local.h from secrets.example.h in repository root
#endif


// Local Wi-Fi and OTA settings. See secrets.example.h in repository root.

// First boot only; keep empty to retain the role's legacy default.
#ifndef BK370_DEVICE_NAME
#ifdef BK370_DEVICE_NAME_TOKEN
#define BK370_STRINGIFY_IMPL(x) #x
#define BK370_STRINGIFY(x) BK370_STRINGIFY_IMPL(x)
#define BK370_DEVICE_NAME BK370_STRINGIFY(BK370_DEVICE_NAME_TOKEN)
#else
#define BK370_DEVICE_NAME ""
#endif
#endif
