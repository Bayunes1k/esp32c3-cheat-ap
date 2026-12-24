// Copyright (C) 2026 Bayunes1k
// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <Arduino.h>

void webPortalInit();
bool webPortalStart();
void webPortalStop();
void webPortalPoll();
bool webPortalIsActive();
void webPortalSetLocked(bool locked);
