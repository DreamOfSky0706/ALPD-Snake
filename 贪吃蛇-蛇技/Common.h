#pragma once

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <WS2tcpip.h>
#include <MSWSock.h>
#pragma comment(lib, "Ws2_32.lib")

#ifndef _WINSOCKAPI_
#define _WINSOCKAPI_
#endif

#include <graphics.h>

#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif
#ifdef rad2
#undef rad2
#endif

#include <cmath>
#include <vector>
#include <deque>
#include <string>
#include <algorithm>
#include <array>
#include <memory>
#include <random>
#include <functional>
#include <tuple>

constexpr int WINDOW_W = 1440;
constexpr int WINDOW_H = 810;
constexpr int VIEW_W = WINDOW_W;
constexpr double PI = 3.14159265358979323846;
constexpr double TWO_PI = PI * 2.0;
