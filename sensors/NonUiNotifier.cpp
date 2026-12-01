/*
 * Copyright (C) 2024 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "NonUiNotifier"

#include <android-base/logging.h>
#include <android-base/unique_fd.h>
#include <linux/xiaomi_touch.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <utility>
#include <vector>
#include <sys/ioctl.h>

#include "NonUiNotifier.h"
#include "SensorNotifierUtils.h"

#define TOUCH_DEV_PATH "/dev/xiaomi-touch"

using android::hardware::Return;
using android::hardware::Void;
using android::hardware::sensors::V1_0::Event;

namespace {

class NonUiSensorCallback : public IEventQueueCallback {
  public:
    NonUiSensorCallback() {
        touch_fd_ = android::base::unique_fd(open(TOUCH_DEV_PATH, O_RDWR));
        if (touch_fd_.get() == -1) {
            LOG(ERROR) << "failed to open " << TOUCH_DEV_PATH;
        }
    }

    Return<void> onEvent(const Event& e) {
        struct touch_mode_request request = {
                .mode = TOUCH_MODE_NONUI_MODE,
                .value = static_cast<int>(e.u.scalar),
        };
        ioctl(touch_fd_.get(), TOUCH_IOC_SET_CUR_VALUE, &request);

        return Void();
    }

  private:
    android::base::unique_fd touch_fd_;
};

}  // namespace

NonUiNotifier::NonUiNotifier(sp<ISensorManager> manager) : SensorNotifier(manager) {
    initializeSensorQueue("xiaomi.sensor.nonui", true, new NonUiSensorCallback());
}

NonUiNotifier::~NonUiNotifier() {
    deactivate();
}

void NonUiNotifier::pollingFunction() {
    const std::vector<const char*> paths = {
            "/sys/class/touch/touch_dev/fod_longpress_gesture_enabled",
            "/sys/class/touch/touch_dev/gesture_single_tap_enabled",
            "/sys/class/touch/touch_dev/gesture_double_tap_enabled"};
    std::vector<android::base::unique_fd> fds;
    std::vector<pollfd> pollfds;
    for (const auto* path : paths) {
        android::base::unique_fd fd(TEMP_FAILURE_RETRY(open(path, O_RDONLY | O_CLOEXEC)));
        if (fd.get() < 0) PLOG(FATAL) << "failed to open " << path;
        pollfds.push_back({.fd = fd.get(), .events = POLLPRI, .revents = 0});
        fds.push_back(std::move(fd));
    }

    bool sensorEnabled = false;
    const auto updateState = [&]() {
        bool enabled = false;
        for (size_t i = 0; i < paths.size(); ++i) {
            // Read every node to acknowledge all pending sysfs notifications.
            const auto state = readBool(pollfds[i].fd);
            CHECK(state.has_value()) << "failed to read " << paths[i];
            enabled |= *state;
        }
        if (enabled == sensorEnabled) return;
        const Result res = enabled
                ? mQueue->enableSensor(mSensorHandle, 20000 /* sample period */, 0 /* latency */)
                : mQueue->disableSensor(mSensorHandle);
        if (res == Result::OK) {
            sensorEnabled = enabled;
        } else {
            LOG(ERROR) << "failed to " << (enabled ? "enable" : "disable")
                       << " sensor, result: " << static_cast<int>(res);
        }
    };

    updateState();
    while (mActive) {
        const int rc = TEMP_FAILURE_RETRY(poll(pollfds.data(), pollfds.size(), -1));
        if (rc < 0) PLOG(FATAL) << "failed to poll touchscreen gesture state";
        for (const auto& fd : pollfds) {
            CHECK((fd.revents & (POLLNVAL | POLLHUP)) == 0) << "gesture state node closed";
        }
        updateState();
    }
}
