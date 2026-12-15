// SPDX-FileCopyrightText: 2026 Paul Woisard
// SPDX-License-Identifier: LGPL-3.0-or-later

#pragma once

#include "galleon/Transport.h"

#include <memory>
#include <vector>

namespace galleon {

// Transport over hidapi (hidraw on Linux, native HID on Windows).
//
// A USB part exposes several HID interfaces (the Stream Deck module has four);
// `interfaceNumber` selects the one to open, or -1 for the first one found.
class HidTransport final : public Transport
{
public:
    HidTransport(std::uint16_t vendorId, std::uint16_t productId, int interfaceNumber = -1);
    // The same part under several product numbers (a hardware revision may show another one): they are tried in order and the first one found is opened.
    HidTransport(std::uint16_t vendorId, std::vector<std::uint16_t> productIds, int interfaceNumber = -1);
    ~HidTransport() override;

    HidTransport(const HidTransport &) = delete;
    HidTransport &operator=(const HidTransport &) = delete;

    bool open() override;
    void close() override;
    [[nodiscard]] bool isOpen() const override;
    [[nodiscard]] QString serialNumber() const override;
    [[nodiscard]] QString openedCollection() const { return m_openedCollection; }

    int getFeatureReport(std::span<std::uint8_t> report) override;
    bool sendFeatureReport(std::span<const std::uint8_t> report) override;
    bool write(std::span<const std::uint8_t> report) override;
    int read(std::span<std::uint8_t> buffer) override;

private:
    struct Device;
    std::uint16_t m_vendorId;
    std::vector<std::uint16_t> m_productIds;
    int m_interfaceNumber;
    std::unique_ptr<Device> m_device;
    QString m_openedCollection;
};

} // namespace galleon
