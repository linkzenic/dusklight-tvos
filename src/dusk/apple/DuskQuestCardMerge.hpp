#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

namespace dusk::quest_card {
using Bytes = std::vector<uint8_t>;
constexpr size_t CardSize = 0x8040;
constexpr size_t SlotSize = 0xa94;
constexpr size_t BankSize = 0x2000;
constexpr std::array<size_t, 2> Banks = {0x4040, 0x6040};
inline uint64_t readBig(const Bytes& data, size_t offset, size_t count) {
    uint64_t value = 0;
    for (size_t i = 0; i < count; ++i) value = (value << 8) | data[offset + i];
    return value;
}
inline size_t slotOffset(size_t bank, size_t slot) { return bank + 8 + slot * SlotSize; }
inline uint64_t time(const Bytes& data, size_t slot) { return readBig(data, slotOffset(Banks[0], slot) + 0x28, 8); }
inline bool sameSlot(const Bytes& lhs, const Bytes& rhs, size_t slot) {
    const auto offset = slotOffset(Banks[0], slot);
    return std::equal(lhs.begin() + offset, lhs.begin() + offset + SlotSize, rhs.begin() + offset);
}
inline uint64_t slotChecksum(const Bytes& data, size_t offset) {
    uint32_t high = 0, low = 0;
    for (size_t i = offset; i < offset + SlotSize - 8; ++i) {
        high += data[i];
        low += ~static_cast<uint32_t>(data[i]);
    }
    return (static_cast<uint64_t>(high) << 32) | low;
}
inline uint32_t bankChecksum(const Bytes& data, size_t offset) {
    uint16_t high = 0, low = 0;
    for (size_t i = offset; i < offset + BankSize - 4; i += 2) {
        const auto value = static_cast<uint16_t>(readBig(data, i, 2));
        high += value;
        low += ~value;
    }
    return (static_cast<uint32_t>(high) << 16) | low;
}
inline uint32_t storedBankChecksum(const Bytes& data, size_t offset, bool little) {
    const size_t end = offset + BankSize - 4;
    uint32_t value = 0;
    for (size_t i = 0; i < 4; ++i) value = (value << 8) | data[end + (little ? 3 - i : i)];
    return value;
}
inline bool valid(const Bytes& data) {
    if (data.size() != CardSize || !std::equal(data.begin(), data.begin() + 6, "GZ2E01")) return false;
    for (const auto bank : Banks) {
        const auto checksum = bankChecksum(data, bank);
        if (checksum != storedBankChecksum(data, bank, false) && checksum != storedBankChecksum(data, bank, true)) return false;
        for (size_t slot = 0; slot < 3; ++slot) {
            const auto offset = slotOffset(bank, slot);
            if (slotChecksum(data, offset) != readBig(data, offset + SlotSize - 8, 8)) return false;
            const auto primary = slotOffset(Banks[0], slot);
            if (!std::equal(data.begin() + offset, data.begin() + offset + SlotSize, data.begin() + primary)) return false;
        }
    }
    return true;
}
inline bool merge(const Bytes& local, const Bytes& cloud, Bytes& result) {
    if (!valid(local) || !valid(cloud)) return false;
    result = local;
    for (size_t slot = 0; slot < 3; ++slot) {
        if (sameSlot(local, cloud, slot)) continue;
        const auto localTime = time(local, slot), cloudTime = time(cloud, slot);
        if (localTime == cloudTime) return false; // Retain both copies for relay conflict review.
        if (cloudTime > localTime) {
            for (const auto bank : Banks) {
                const auto offset = slotOffset(bank, slot);
                std::copy_n(cloud.begin() + offset, SlotSize, result.begin() + offset);
            }
        }
    }
    bool cloudSlots = true, localSlots = true;
    for (size_t slot = 0; slot < 3; ++slot) {
        cloudSlots &= sameSlot(result, cloud, slot);
        localSlots &= sameSlot(result, local, slot);
    }
    if (cloudSlots) result = cloud;
    else if (localSlots) result = local;
    else {
        for (const auto bank : Banks) {
            const auto checksum = bankChecksum(result, bank);
            const bool little = bankChecksum(local, bank) == storedBankChecksum(local, bank, true);
            auto offset = bank + BankSize - 4;
            for (size_t i = 0; i < 4; ++i) result[offset + (little ? i : 3 - i)] = static_cast<uint8_t>(checksum >> (8 * i));
        }
    }
    return valid(result);
}
} // namespace dusk::quest_card
