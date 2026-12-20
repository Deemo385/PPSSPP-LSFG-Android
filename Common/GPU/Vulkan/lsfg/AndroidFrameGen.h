// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

class Path;
class VulkanContext;
struct VkPresentInfoKHR;

namespace AndroidFrameGen {
enum class Status { Idle, Unsupported, NeedFifo, Missing, Invalid, Ready, Failed, Active, Bypass, Overloaded, Reduced };
Status GetStatus();
int GetOutputFPS();
bool Import(const Path &source);
bool HasDll();
void NoteFrame(float refreshRate, unsigned int vblank, bool normalSpeed);
void SetDevice(bool supported, bool fp16);
bool CanTransfer();
void SetSwapchain(bool supported, bool fifo);
void Shutdown();
bool Present(VulkanContext *context, const VkPresentInfoKHR &present, int &result);
}
