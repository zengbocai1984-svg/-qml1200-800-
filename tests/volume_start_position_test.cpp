#include "../Common/VolumeStartPosition.h"

#include <cmath>
#include <iostream>

int main()
{
    bool clamped = false;
    const int32_t currentConfiguredStart = 642342768;
    const int32_t negativeLimit = 642413582;
    const int32_t positiveLimit = 642879620;
    const int32_t observedNegativeLimitSwitch = 642413582;
    const int32_t safeStart = clampVolumeStartPositionToLimitGuard(currentConfiguredStart,
                                                                   negativeLimit,
                                                                   positiveLimit,
                                                                   653.8816,
                                                                   2.1985,
                                                                   SAFE_VOLUME_START_LIMIT_MARGIN_MM,
                                                                   &clamped);
    const double effectiveUnitsPerMm = 653.8816 * 2.1985;
    const int32_t requiredGuardedStart = negativeLimit + static_cast<int32_t>(std::lround(30.0 * effectiveUnitsPerMm));
    if (!clamped || safeStart < requiredGuardedStart || safeStart <= observedNegativeLimitSwitch) {
        std::cerr << "volume start was not moved beyond observed reverse limit: "
                  << safeStart << std::endl;
        return 1;
    }

    const double correctedEightLiterTravelMm = ((8.0 * 1000000.0) / (3.14159265358979323846 * 100.0 * 100.0) - 1.12) / 0.994;
    const int32_t eightLiterTarget = safeStart + static_cast<int32_t>(std::lround(correctedEightLiterTravelMm * effectiveUnitsPerMm));
    if (eightLiterTarget >= positiveLimit) {
        std::cerr << "safe volume start leaves insufficient 8L travel: target="
                  << eightLiterTarget << " positiveLimit=" << positiveLimit << std::endl;
        return 1;
    }

    clamped = false;
    const int32_t alreadySafe = clampVolumeStartPositionToLimitGuard(safeStart + 20000,
                                                                     negativeLimit,
                                                                     positiveLimit,
                                                                     653.8816,
                                                                     2.1985,
                                                                     5.0,
                                                                     &clamped);
    if (clamped || alreadySafe != safeStart + 20000) {
        std::cerr << "safe volume start was unexpectedly changed: "
                  << alreadySafe << std::endl;
        return 1;
    }

    clamped = false;
    const int32_t reversedSafeStart = clampVolumeStartPositionToLimitGuard(950,
                                                                          1000,
                                                                          0,
                                                                          10.0,
                                                                          1.0,
                                                                          10.0,
                                                                          &clamped);
    if (!clamped || reversedSafeStart != 900) {
        std::cerr << "reversed-axis guard failed: " << reversedSafeStart << std::endl;
        return 1;
    }

    return 0;
}
