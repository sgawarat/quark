// SPDX-FileCopyrightText: 2021 sgawarat <sgawarat@gmail.com>
// SPDX-License-Identifier: GPL-2.0-or-later

/**
 * @file wait.cpp
 * @brief 待機関数
 */
#include <chrono>
#include <cstdint>
#include <thread>

extern "C" {
#include "quark/quantum/system/_wait.h"  // IWYU pragma: keep

void wait_ms(uintptr_t millisec) {
  if (millisec > 0) std::this_thread::sleep_for(std::chrono::milliseconds(millisec));
}
}  // extern "C"
