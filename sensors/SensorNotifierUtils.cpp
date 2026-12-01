/*
 * Copyright (C) 2024 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "SensorNotifierUtils"

#include <android-base/logging.h>
#include <unistd.h>

#include "SensorNotifierUtils.h"

std::optional<bool> readBool(int fd) {
    if (TEMP_FAILURE_RETRY(lseek(fd, 0, SEEK_SET)) < 0) {
        PLOG(ERROR) << "failed to seek bool fd";
        return std::nullopt;
    }
    char c;
    const ssize_t rc = TEMP_FAILURE_RETRY(read(fd, &c, sizeof(c)));
    if (rc < 0) {
        PLOG(ERROR) << "failed to read bool fd";
        return std::nullopt;
    }
    if (rc == 0) {
        LOG(ERROR) << "unexpected EOF reading bool fd";
        return std::nullopt;
    }
    return c != '0';
}

std::shared_ptr<disp_event_resp> parseDispEvent(int fd) {
    disp_event header;
    ssize_t headerSize = read(fd, &header, sizeof(header));
    if (headerSize < sizeof(header)) {
        LOG(ERROR) << "unexpected display event header size: " << headerSize;
        return nullptr;
    }

    std::shared_ptr<disp_event_resp> response(static_cast<disp_event_resp*>(malloc(header.length)),
                                              free);
    if (!response) {
        LOG(ERROR) << "failed to allocate memory for display event response";
        return nullptr;
    }
    response->base = header;

    int dataLength = response->base.length - sizeof(response->base);
    if (dataLength < 0) {
        LOG(ERROR) << "invalid data length: " << response->base.length;
        return nullptr;
    }

    ssize_t dataSize = read(fd, &response->data, dataLength);
    if (dataSize < dataLength) {
        LOG(ERROR) << "unexpected display event data size: " << dataSize;
        return nullptr;
    }

    return response;
}
