/*
 * Stream Notify
 * Copyright (C) 2026 Stream Notify contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include <functional>

namespace stream_notify {

bool installControlsButton(std::function<void()> onClick);
void refreshControlsButton();
void removeControlsButton();

} // namespace stream_notify
