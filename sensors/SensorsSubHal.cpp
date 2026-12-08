/*
 * SPDX-FileCopyrightText: The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 *
 * Sensors MultiHAL 2.0 wrapper SubHAL for realme 10 4G (RMX3630).
 *
 * RMX3630's MTK sensorhub exposes the under-screen TCS3701 ambient light
 * sensor as OPLUS custom type android.sensor.wise_light (65627) rather than
 * standard android.sensor.light (5), causing AOSP AutomaticBrightnessController
 * to find no light sensor (mLightSensor=null).
 *
 * This wrapper delegates all sensors to android.hardware.sensors@2.X-subhal-mediatek.so
 * and synthesizes a standard SensorType::LIGHT (5) sensor backed by wise_light (65627).
 */

#include <SubHal.h>
#include <android-base/logging.h>
#include <dlfcn.h>

#include <algorithm>
#include <atomic>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

using ::android::sp;
using ::android::hardware::hidl_handle;
using ::android::hardware::hidl_string;
using ::android::hardware::hidl_vec;
using ::android::hardware::Return;
using ::android::hardware::Void;
using ::android::hardware::sensors::V1_0::Event;
using ::android::hardware::sensors::V1_0::MetaDataEventType;
using ::android::hardware::sensors::V1_0::OperationMode;
using ::android::hardware::sensors::V1_0::RateLevel;
using ::android::hardware::sensors::V1_0::Result;
using ::android::hardware::sensors::V1_0::SensorFlagBits;
using ::android::hardware::sensors::V1_0::SensorInfo;
using ::android::hardware::sensors::V1_0::SensorType;
using ::android::hardware::sensors::V1_0::SharedMemInfo;
using ::android::hardware::sensors::V2_0::implementation::IHalProxyCallback;
using ::android::hardware::sensors::V2_0::implementation::ISensorsSubHal;
using ::android::hardware::sensors::V2_0::implementation::ScopedWakelock;

namespace {

constexpr auto kWiseLightType = static_cast<SensorType>(65627);
constexpr int32_t kVirtualLightHandle = 0x0001005b;

class Rmx3630LightSubHal final : public ISensorsSubHal {
  public:
    Rmx3630LightSubHal() {
        lib_handle_ = dlopen("/vendor/lib64/hw/android.hardware.sensors@2.X-subhal-mediatek.so",
                             RTLD_NOW);
        if (!lib_handle_) {
            lib_handle_ = dlopen("android.hardware.sensors@2.X-subhal-mediatek.so", RTLD_NOW);
        }
        if (!lib_handle_) {
            LOG(FATAL) << "Failed to dlopen MTK sensors subHAL: " << dlerror();
        }
        auto get_subhal = reinterpret_cast<ISensorsSubHal* (*)(uint32_t*)>(
                dlsym(lib_handle_, "sensorsHalGetSubHal"));
        if (!get_subhal) {
            LOG(FATAL) << "Missing sensorsHalGetSubHal symbol in MTK subHAL";
        }
        uint32_t version = 0;
        impl_ = get_subhal(&version);
        if (!impl_) {
            LOG(FATAL) << "MTK sensorsHalGetSubHal returned nullptr";
        }
        LOG(INFO) << "Loaded backend MTK sensors subHAL (version=0x" << std::hex << version << ")";
    }

    ~Rmx3630LightSubHal() override {
        if (lib_handle_) {
            dlclose(lib_handle_);
        }
    }

    Return<void> getSensorsList(getSensorsList_cb _hidl_cb) override {
        return impl_->getSensorsList([this, &_hidl_cb](const hidl_vec<SensorInfo>& list) {
            std::vector<SensorInfo> out(list.begin(), list.end());
            bool has_std_light = false;
            const SensorInfo* wise_light = nullptr;

            for (const auto& s : list) {
                if (s.type == SensorType::LIGHT) {
                    has_std_light = true;
                } else if (s.type == kWiseLightType ||
                           s.typeAsString == "android.sensor.wise_light") {
                    wise_light = &s;
                }
            }

            if (!has_std_light && wise_light != nullptr) {
                wise_light_handle_.store(wise_light->sensorHandle);
                SensorInfo light = *wise_light;
                light.sensorHandle = kVirtualLightHandle;
                light.name = "tcs3701 light";
                light.vendor = "ams";
                light.version = 1;
                light.type = SensorType::LIGHT;
                light.typeAsString = "android.sensor.light";
                light.maxRange = 65535.0f;
                light.resolution = 1.0f;
                light.fifoReservedEventCount = 0;
                light.fifoMaxEventCount = 0;
                light.flags = static_cast<uint32_t>(SensorFlagBits::ON_CHANGE_MODE);
                out.push_back(light);
                LOG(INFO) << "Synthesized SensorType::LIGHT handle=" << kVirtualLightHandle
                          << " from wise_light handle=" << wise_light->sensorHandle;
            }
            _hidl_cb(out);
        });
    }

    Return<Result> setOperationMode(OperationMode mode) override {
        return impl_->setOperationMode(mode);
    }

    Return<Result> activate(int32_t sensor_handle, bool enabled) override {
        const int32_t wise_handle = wise_light_handle_.load();
        const bool is_virtual = (sensor_handle == kVirtualLightHandle);
        if (!is_virtual && (wise_handle < 0 || sensor_handle != wise_handle)) {
            return impl_->activate(sensor_handle, enabled);
        }
        if (wise_handle < 0) {
            return Result::BAD_VALUE;
        }

        std::lock_guard<std::mutex> lock(control_mutex_);
        const bool was_active = raw_enabled_.load() || light_enabled_.load();
        const bool next_raw = is_virtual ? raw_enabled_.load() : enabled;
        const bool next_light = is_virtual ? enabled : light_enabled_.load();
        const bool should_be_active = next_raw || next_light;

        if (was_active != should_be_active) {
            Result res = impl_->activate(wise_handle, should_be_active);
            if (res != Result::OK) {
                return res;
            }
        }
        raw_enabled_.store(next_raw);
        light_enabled_.store(next_light);
        return Result::OK;
    }

    Return<Result> batch(int32_t sensor_handle, int64_t sampling_period_ns,
                         int64_t max_report_latency_ns) override {
        const int32_t wise_handle = wise_light_handle_.load();
        if (sensor_handle == kVirtualLightHandle) {
            if (wise_handle < 0) {
                return Result::BAD_VALUE;
            }
            return impl_->batch(wise_handle, sampling_period_ns, max_report_latency_ns);
        }
        return impl_->batch(sensor_handle, sampling_period_ns, max_report_latency_ns);
    }

    Return<Result> flush(int32_t sensor_handle) override {
        const int32_t wise_handle = wise_light_handle_.load();
        const bool is_virtual = (sensor_handle == kVirtualLightHandle);
        if (!is_virtual && (wise_handle < 0 || sensor_handle != wise_handle)) {
            return impl_->flush(sensor_handle);
        }
        if (wise_handle < 0) {
            return Result::BAD_VALUE;
        }

        {
            std::lock_guard<std::mutex> lock(control_mutex_);
            const bool active = is_virtual ? light_enabled_.load() : raw_enabled_.load();
            if (!active) {
                return Result::BAD_VALUE;
            }
        }

        {
            std::lock_guard<std::mutex> lock(flush_mutex_);
            pending_flushes_.push_back(is_virtual);
        }
        Result res = impl_->flush(wise_handle);
        if (res != Result::OK) {
            std::lock_guard<std::mutex> lock(flush_mutex_);
            if (!pending_flushes_.empty()) {
                pending_flushes_.pop_back();
            }
        }
        return res;
    }

    Return<Result> injectSensorData(const Event& event) override {
        return impl_->injectSensorData(event);
    }

    Return<void> registerDirectChannel(const SharedMemInfo& mem,
                                       registerDirectChannel_cb _hidl_cb) override {
        return impl_->registerDirectChannel(mem, _hidl_cb);
    }

    Return<Result> unregisterDirectChannel(int32_t channel_handle) override {
        return impl_->unregisterDirectChannel(channel_handle);
    }

    Return<void> configDirectReport(int32_t sensor_handle, int32_t channel_handle, RateLevel rate,
                                    configDirectReport_cb _hidl_cb) override {
        return impl_->configDirectReport(sensor_handle, channel_handle, rate, _hidl_cb);
    }

    Return<void> debug(const hidl_handle& fd, const hidl_vec<hidl_string>& args) override {
        return impl_->debug(fd, args);
    }

    const std::string getName() override { return "rmx3630-light-subhal"; }

    Return<Result> initialize(const sp<IHalProxyCallback>& halProxyCallback) override {
        callback_ = new ProxyCallback(this, halProxyCallback);
        return impl_->initialize(callback_);
    }

  private:
    class ProxyCallback final : public IHalProxyCallback {
      public:
        ProxyCallback(Rmx3630LightSubHal* parent, const sp<IHalProxyCallback>& upstream)
            : parent_(parent), upstream_(upstream) {}

        Return<void> onDynamicSensorsConnected(const hidl_vec<SensorInfo>& sensorInfos) override {
            return upstream_->onDynamicSensorsConnected(sensorInfos);
        }

        Return<void> onDynamicSensorsDisconnected(const hidl_vec<int32_t>& sensorHandles) override {
            return upstream_->onDynamicSensorsDisconnected(sensorHandles);
        }

        void postEvents(const std::vector<Event>& events, ScopedWakelock wakelock) override {
            parent_->onBackendEvents(events, std::move(wakelock), upstream_);
        }

        ScopedWakelock createScopedWakelock(bool lock) override {
            return upstream_->createScopedWakelock(lock);
        }

      private:
        Rmx3630LightSubHal* parent_;
        sp<IHalProxyCallback> upstream_;
    };

    void onBackendEvents(const std::vector<Event>& events, ScopedWakelock wakelock,
                         const sp<IHalProxyCallback>& upstream) {
        const int32_t wise_handle = wise_light_handle_.load();
        std::vector<Event> out;
        out.reserve(events.size() + 4);

        for (const auto& ev : events) {
            if (ev.sensorType == SensorType::META_DATA &&
                ev.u.meta.what == MetaDataEventType::META_DATA_FLUSH_COMPLETE &&
                wise_handle >= 0 && ev.sensorHandle == wise_handle) {
                bool for_virtual = false;
                {
                    std::lock_guard<std::mutex> lock(flush_mutex_);
                    if (!pending_flushes_.empty()) {
                        for_virtual = pending_flushes_.front();
                        pending_flushes_.pop_front();
                    }
                }
                Event flush_ev = ev;
                if (for_virtual) {
                    flush_ev.sensorHandle = kVirtualLightHandle;
                }
                out.push_back(flush_ev);
                continue;
            }

            if (wise_handle >= 0 && ev.sensorHandle == wise_handle) {
                if (raw_enabled_.load()) {
                    out.push_back(ev);
                }
                if (light_enabled_.load()) {
                    Event light_ev{};
                    light_ev.timestamp = ev.timestamp;
                    light_ev.sensorHandle = kVirtualLightHandle;
                    light_ev.sensorType = SensorType::LIGHT;
                    light_ev.u.scalar = std::max(0.0f, ev.u.data[0]);
                    out.push_back(light_ev);
                }
                continue;
            }

            out.push_back(ev);
        }

        if (!out.empty()) {
            upstream->postEvents(out, std::move(wakelock));
        }
    }

    void* lib_handle_ = nullptr;
    ISensorsSubHal* impl_ = nullptr;
    sp<IHalProxyCallback> callback_;

    std::atomic<int32_t> wise_light_handle_{-1};
    std::mutex control_mutex_;
    std::atomic<bool> raw_enabled_{false};
    std::atomic<bool> light_enabled_{false};

    std::mutex flush_mutex_;
    std::deque<bool> pending_flushes_;
};

}  // namespace

__attribute__((visibility("default"))) extern "C" ISensorsSubHal* sensorsHalGetSubHal(
        uint32_t* version) {
    static Rmx3630LightSubHal sub_hal;
    *version = SUB_HAL_2_0_VERSION;
    return &sub_hal;
}
