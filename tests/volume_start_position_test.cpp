#include "../Common/VolumeStartPosition.h"

#include <cmath>
#include <iostream>

int main()
{
    bool clamped = false;
    const int32_t currentConfiguredStart = 642879620;
    const int32_t negativeLimit = 642413582;
    const int32_t positiveLimit = 642879620;
    const int32_t safeStart = clampVolumeStartPositionToLimitGuard(currentConfiguredStart,
                                                                   negativeLimit,
                                                                   positiveLimit,
                                                                   653.8816,
                                                                   2.1985,
                                                                   SAFE_VOLUME_START_LIMIT_MARGIN_MM,
                                                                   &clamped);
    const double effectiveUnitsPerMm = 653.8816 * 2.1985;
    const int32_t requiredGuardedStart = positiveLimit - static_cast<int32_t>(std::lround(SAFE_VOLUME_START_LIMIT_MARGIN_MM * effectiveUnitsPerMm));
    if (!clamped || safeStart != requiredGuardedStart) {
        std::cerr << "volume start was not moved away from the positive software limit: "
                  << safeStart << std::endl;
        return 1;
    }

    const double correctedEightLiterTravelMm = ((8.0 * 1000000.0) / (3.14159265358979323846 * 100.0 * 100.0) - 1.12) / 0.994;
    const int32_t eightLiterTarget = safeStart - static_cast<int32_t>(std::lround(correctedEightLiterTravelMm * effectiveUnitsPerMm));
    if (eightLiterTarget <= negativeLimit) {
        std::cerr << "safe volume start leaves insufficient 8L exhale travel: target="
                  << eightLiterTarget << " negativeLimit=" << negativeLimit << std::endl;
        return 1;
    }

    clamped = false;
    const int32_t alreadySafe = clampVolumeStartPositionToLimitGuard(safeStart - 20000,
                                                                     negativeLimit,
                                                                     positiveLimit,
                                                                     653.8816,
                                                                     2.1985,
                                                                     5.0,
                                                                     &clamped);
    if (clamped || alreadySafe != safeStart - 20000) {
        std::cerr << "safe volume start was unexpectedly changed: "
                  << alreadySafe << std::endl;
        return 1;
    }

    clamped = false;
    const int32_t reversedSafeStart = clampVolumeStartPositionToLimitGuard(50,
                                                                          1000,
                                                                          0,
                                                                          10.0,
                                                                          1.0,
                                                                          10.0,
                                                                          &clamped);
    if (!clamped || reversedSafeStart != 100) {
        std::cerr << "reversed-axis guard failed: " << reversedSafeStart << std::endl;
        return 1;
    }

    clamped = false;
    const int32_t reversedLimitSafeStart = clampVolumeStartPositionToLimitGuard(0,
                                                                               1000,
                                                                               0,
                                                                               10.0,
                                                                               1.0,
                                                                               SAFE_VOLUME_START_LIMIT_MARGIN_MM,
                                                                               &clamped);
    const int32_t reversedRequiredStart = static_cast<int32_t>(std::lround(SAFE_VOLUME_START_LIMIT_MARGIN_MM * 10.0));
    if (!clamped || reversedLimitSafeStart != reversedRequiredStart) {
        std::cerr << "reversed-axis software-limit margin failed: "
                  << reversedLimitSafeStart << std::endl;
        return 1;
    }

    return 0;
}
