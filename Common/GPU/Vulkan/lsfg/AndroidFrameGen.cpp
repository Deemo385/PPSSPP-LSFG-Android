// SPDX-License-Identifier: GPL-3.0-or-later
// Android integration of the PPSSPP-nx 1.2.2 LSFG Vulkan bridge.
#include "AndroidFrameGen.h"
#include "Common/GPU/Vulkan/VulkanContext.h"
#include "Common/File/FileUtil.h"
#include "Core/Config.h"
#include "Core/System.h"
#include "lsfg_bridge.h"
#include <algorithm>
#include <android/log.h>
#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>

namespace AndroidFrameGen {
namespace {
struct Frame {
	unsigned int sequence = 0;
	unsigned int vblank = 0;
	float refresh = 60;
	int multiplier = 2;
	int flow = 50;
	bool enabled = false;
	bool performance = true;
	bool half = true;
};
std::mutex frameLock;
Frame pending;
std::atomic<Status> status{Status::Idle};
std::atomic<unsigned int> generation{0};
std::atomic<bool> deviceReady{false}, transferReady{false}, fifoReady{false};
bool deviceHalf = false;

// Only accessed by the Vulkan thread or while the rendering queue is stopped.
LsfgNxRuntime *runtime = nullptr;
unsigned int consumed = 0, previousBlank = 0, loaded = 0;
int options = -1;
bool failed = false;
double credit = 0.0;
using Clock = std::chrono::steady_clock;
Clock::time_point lastFrame, sampleStart;
std::atomic<int> outputFPS{0};
unsigned int submitted = 0;

// Estimate headroom from emulated time against wall time. Android may report
// a 120 Hz panel while restricting this surface to 60 presentations per second.
struct SpeedGuard {
	int limit = 3;
	int retrySeconds = 8;
	unsigned ticks = 0;
	Clock::time_point start{}, retry{};

	constexpr void Observe(Clock::time_point now, unsigned blanks, int capacity) {
		if (start == Clock::time_point{}) {
			start = now;
			return;
		}
		ticks += blanks;
		const double elapsed = std::chrono::duration<double>(now - start).count();
		if (elapsed < 0.8)
			return;
		const double speed = ticks / (60.0 * elapsed);
		ticks = 0;
		start = now;
		if (speed < 0.9) {
			limit = std::min(limit, capacity) > 1 ? 1 : 0;
			retry = now + std::chrono::seconds(retrySeconds);
			retrySeconds = std::min(60, retrySeconds * 2);
		} else if (limit < capacity && speed >= 0.98 && now >= retry) {
			limit = capacity;
		}
	}
};
constexpr bool CheckSpeedGuard() {
	SpeedGuard test;
	auto t = Clock::time_point{} + std::chrono::seconds(1);
	test.Observe(t, 0, 3);
	test.Observe(t + std::chrono::seconds(1), 30, 3);
	if (test.limit != 1)
		return false;
	test.Observe(t + std::chrono::seconds(2), 60, 3);
	if (test.limit != 1)
		return false;
	test.Observe(t + std::chrono::seconds(9), 420, 3);
	if (test.limit != 3)
		return false;
	test.Observe(t + std::chrono::seconds(10), 40, 3);
	test.Observe(t + std::chrono::seconds(11), 45, 3);
	return test.limit == 0;
}
static_assert(CheckSpeedGuard());
SpeedGuard guard;

// Output frames per PSP flip, bounded by panel refresh and the selected maximum.
constexpr double OutputRatio(int capacity, float refresh, unsigned int blanks) {
	return std::min<double>(capacity + 1, refresh * blanks / 60.0);
}
static_assert(OutputRatio(1, 60, 2) == 2);
static_assert(OutputRatio(3, 60, 1) == 1);
static_assert(OutputRatio(3, 90, 2) == 3);
static_assert(OutputRatio(3, 120, 2) == 4);
static_assert(OutputRatio(1, 120, 2) == 2);
static_assert(OutputRatio(3, 60, 3) == 3);
static_assert(OutputRatio(3, 90, 1) == 1.5);

Path DllPath() {
	return g_Config.internalDataDirectory / "Lossless.dll";
}

void Reset() {
	if (runtime)
		lsfg_nx_reset_history(runtime);
	guard = {};
	lastFrame = {};
	sampleStart = {};
	outputFPS = 0;
	submitted = 0;
	credit = 0.0;
}

void Release() {
	lsfg_nx_destroy(runtime);
	runtime = nullptr;
	Reset();
}

bool Start(VulkanContext *ctx, const Frame &frame, int capacity) {
	const Path dll = DllPath();
	if (!File::Exists(dll)) {
		status = Status::Missing;
		return false;
	}
	bool half = frame.half && deviceHalf && lsfg_check_dll(dll.c_str(), true);
	if (!half && !lsfg_check_dll(dll.c_str(), false)) {
		status = Status::Invalid;
		return false;
	}
	status = Status::Failed;
	LsfgNxCreateInfo info{};
	info.instance = ctx->GetInstance();
	info.physical_device = ctx->GetCurrentPhysicalDevice();
	info.device = ctx->GetDevice();
	info.queue = ctx->GetGraphicsQueue();
	info.queue_family_index = ctx->GetGraphicsQueueFamilyIndex();
	info.get_instance_proc_addr = vkGetInstanceProcAddr;
	info.swapchain = ctx->GetSwapchain();
	info.extent = { (uint32_t)ctx->GetBackbufferWidth(), (uint32_t)ctx->GetBackbufferHeight() };
	if (vkGetSwapchainImagesKHR(info.device, info.swapchain, &info.swapchain_image_count, nullptr) != VK_SUCCESS || !info.swapchain_image_count)
		return false;
	std::vector<VkImage> images(info.swapchain_image_count);
	if (vkGetSwapchainImagesKHR(info.device, info.swapchain, &info.swapchain_image_count, images.data()) != VK_SUCCESS)
		return false;
	info.swapchain_images = images.data();
	const Path cache = g_Config.appCacheDirectory / "lsfg-cache.bin";
	info.shader_dll_path = dll.c_str();
	info.pipeline_cache_path = cache.c_str();
	info.performance_mode = frame.performance;
	info.flow_scale = frame.flow / 100.0f;
	info.max_generated_frames = capacity;
	info.allow_fp16 = half;
	runtime = lsfg_nx_create(&info);
	if (!runtime && half && lsfg_check_dll(dll.c_str(), false)) {
		info.allow_fp16 = false;
		runtime = lsfg_nx_create(&info);
	}
	__android_log_print(ANDROID_LOG_INFO, "PPSSPP-LSFG", "Runtime %s %ux%u max=%d fp16=%d flow=%d%%",
		runtime ? "ready" : "failed", info.extent.width, info.extent.height, capacity + 1, info.allow_fp16, frame.flow);
	return runtime != nullptr;
}
}  // namespace

bool HasDll() {
	return File::Exists(DllPath());
}

bool Import(const Path &source) {
	const Path tmp = g_Config.internalDataDirectory / "Lossless.tmp";
	FILE *src = File::OpenCFile(source, "rb");
	if (!src)
		return false;
	FILE *dst = File::OpenCFile(tmp, "wb");
	if (!dst) {
		fclose(src);
		return false;
	}
	// The Android picker can return a stream with no known length.
	char buf[16384];
	size_t total = 0;
	bool ok = true;
	while (size_t n = fread(buf, 1, sizeof(buf), src)) {
		total += n;
		if (total > 128 * 1024 * 1024 || fwrite(buf, 1, n, dst) != n) {
			ok = false;
			break;
		}
	}
	ok = ok && !ferror(src);
	fclose(src);
	if (fclose(dst) || !ok || !lsfg_check_dll(tmp.c_str(), false) || !File::Rename(tmp, DllPath())) {
		File::Delete(tmp, true);
		return false;
	}
	generation++;
	status = Status::Ready;
	return true;
}

void NoteFrame(float refresh, unsigned int vblank, bool normalSpeed) {
	std::lock_guard<std::mutex> lock(frameLock);
	pending.enabled = g_Config.bFrameGeneration && normalSpeed;
	if (!pending.enabled)
		return;
	++pending.sequence;
	pending.vblank = vblank;
	pending.refresh = refresh >= 24 && refresh <= 360 ? refresh : 60;
	pending.flow = std::clamp(g_Config.iFrameGenFlow, 25, 100);
	pending.multiplier = std::clamp(g_Config.iFrameGenMultiplier, 1, 4);
	pending.performance = g_Config.bFrameGenPerformance;
	pending.half = g_Config.bFrameGenFP16;
}

void SetDevice(bool supported, bool fp16) {
	deviceReady = supported;
	deviceHalf = fp16;
}

bool CanTransfer() {
	return deviceReady;
}

void SetSwapchain(bool supported, bool fifo) {
	transferReady = supported;
	fifoReady = fifo;
	__android_log_print(ANDROID_LOG_INFO, "PPSSPP-LSFG", "Vulkan device=%d fp16=%d transfer=%d fifo=%d",
		(int)deviceReady.load(), deviceHalf, supported, fifo);
}

int GetOutputFPS() {
	const auto current = status.load();
	return current == Status::Active || current == Status::Reduced ? outputFPS.load() : 0;
}

Status GetStatus() {
	if (!deviceReady || !transferReady)
		return Status::Unsupported;
	if (!fifoReady)
		return Status::NeedFifo;
	return status;
}

void Shutdown() {
	Release();
	failed = false;
	options = -1;
	transferReady = false;
	status = Status::Idle;
}

bool Present(VulkanContext *ctx, const VkPresentInfoKHR &present, int &result) {
	if (!transferReady || !fifoReady)
		return false;
	Frame frame;
	{
		std::lock_guard<std::mutex> lock(frameLock);
		frame = pending;
	}
	const auto ui = GetUIState();
	if (!frame.enabled || ui != UISTATE_INGAME) {
		if (runtime && lastFrame != Clock::time_point{})
			Reset();
		if ((!frame.enabled || ui == UISTATE_MENU) && runtime) {
			Release();
			status = Status::Idle;
		}
		if (!frame.enabled || ui == UISTATE_MENU)
			failed = false;
		consumed = frame.sequence;
		return false;
	}
	if (consumed == frame.sequence)
		return false;
	consumed = frame.sequence;
	const int capacity = frame.multiplier == 1 ? 3 : frame.multiplier - 1;
	const int key = frame.flow * 16 + capacity * 4 + frame.half * 2 + frame.performance;
	const unsigned int revision = generation.load();
	if (key != options || loaded != revision) {
		Release();
		loaded = revision;
		options = key;
		failed = false;
	}
	if (failed)
		return false;

	const auto now = Clock::now();
	unsigned int blanks = frame.vblank - previousBlank;
	previousBlank = frame.vblank;
	if (!blanks || blanks > 6 || lastFrame == Clock::time_point{} ||
		now - lastFrame > std::chrono::milliseconds(150)) {
		Reset();
		lastFrame = now;
		return false;
	}
	lastFrame = now;

	// A PSP vblank is about 1/60 s. Never queue more images than the panel can display.
	if (runtime) {
		const int oldLimit = guard.limit;
		guard.Observe(now, blanks, capacity);
		if (guard.limit != oldLimit) {
			__android_log_print(ANDROID_LOG_INFO, "PPSSPP-LSFG", "Speed guard: maximum %dx", guard.limit + 1);
			lsfg_nx_reset_history(runtime);
			sampleStart = {};
			submitted = 0;
			outputFPS = 0;
			credit = 0.0;
		}
		if (guard.limit == 0) {
			status = Status::Overloaded;
			return false;
		}
	}
	const int allowed = std::min(capacity, guard.limit);
	const double ratio = OutputRatio(allowed, frame.refresh, blanks);
	if (ratio < 1.02) {
		if (runtime)
			lsfg_nx_reset_history(runtime);
		credit = 0.0;
		sampleStart = {};
		submitted = 0;
		outputFPS = 0;
		status = Status::Bypass;
		return false;
	}
	credit += ratio - 1.0;
	const unsigned int count = std::min<unsigned int>(capacity, (unsigned int)(credit + 0.001));
	credit = std::max(0.0, credit - count);
	if (!runtime && !Start(ctx, frame, capacity)) {
		failed = true;
		return false;
	}
	float times[3]{};
	for (unsigned int i = 0; i < count; ++i)
		times[i] = (float)(i + 1) / (count + 1);
	uint32_t generated = 0;
	VkResult res = VK_SUCCESS;
	// At 30 -> 60 on a 120 Hz panel, FIFO otherwise shows both images back-to-back.
	// Bound the delay to half a source frame and leave full-refresh output alone.
	const uint64_t interval = count == 1 && frame.refresh * blanks >= 235.0 ?
		(uint64_t)(1.0e9 * blanks / 120.0) : 0;
	if (!lsfg_nx_present(runtime, ctx->GetGraphicsQueue(), &present, times, count, interval, &generated, &res))
		return false;
	if (res == VK_ERROR_INITIALIZATION_FAILED) {
		// The bridge may already have consumed the renderer's wait semaphore.
		failed = true;
		status = Status::Failed;
		res = VK_ERROR_OUT_OF_DATE_KHR;
	} else if (res == VK_SUCCESS || res == VK_SUBOPTIMAL_KHR) {
		if (generated)
			status = allowed < capacity ? Status::Reduced : Status::Active;
		auto end = Clock::now();
		if (sampleStart == Clock::time_point{}) {
			sampleStart = end;
		} else {
			submitted += 1 + generated;
			double seconds = std::chrono::duration<double>(end - sampleStart).count();
			if (seconds >= 1.0) {
				outputFPS = (int)std::lround(submitted / seconds);
				__android_log_print(ANDROID_LOG_DEBUG, "PPSSPP-LSFG", "Submitted %.1f fps, refresh %.1f Hz, vblanks %u, generated %u",
					submitted / seconds, frame.refresh, blanks, generated);
				submitted = 0;
				sampleStart = end;
			}
		}
	}
	result = res;
	return true;
}
}  // namespace AndroidFrameGen
