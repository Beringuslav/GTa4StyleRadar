#pragma once

#include <cmath>
#include <algorithm>

namespace gt4sr::radar
{
    // GTA IV Complete Edition (Steam 1.2.0.59) data/hud.dat [HD]:
    // HUD_RADAR height = 0.211 of the display viewport height.
    inline constexpr double kGta4HdRadarHeightRatio = 0.211;
    // Normalized rightward correction, refined by the user's follow-up alignment observation.
    inline constexpr double kRadarArtworkHorizontalOffsetRatio = 0.008;

    struct RadarArtworkLayout
    {
        double centerX = 0.0;
        double centerY = 0.0;
        double radius = 0.0;
    };

    // Keep the map anchor with GTA V's native minimap mask. Only the artwork
    // diameter uses the GTA IV HD reference. Height normalization prevents
    // ultrawide displays from scaling the circle disproportionately.
    inline bool BuildGta4HdRadarArtworkLayout(
        double viewportWidth, double viewportHeight,
        double maskX, double maskY, double maskWidth, double maskHeight,
        double measuredOuterAlphaRadius, RadarArtworkLayout& output) noexcept
    {
        if (!std::isfinite(viewportWidth) || !std::isfinite(viewportHeight) ||
            !std::isfinite(maskX) || !std::isfinite(maskY) ||
            !std::isfinite(maskWidth) || !std::isfinite(maskHeight) ||
            !std::isfinite(measuredOuterAlphaRadius) ||
            viewportWidth <= 0.0 || viewportHeight <= 0.0 ||
            maskWidth <= 0.0 || maskHeight <= 0.0 ||
            measuredOuterAlphaRadius <= 0.0 || measuredOuterAlphaRadius > 1.0)
            return false;

        RadarArtworkLayout candidate{};
        candidate.centerX = (maskX + maskWidth * 0.5 +
            kRadarArtworkHorizontalOffsetRatio) * viewportWidth;
        candidate.centerY = (1.0 - maskY - maskHeight * 0.5) * viewportHeight;
        candidate.radius = viewportHeight * kGta4HdRadarHeightRatio * 0.5 /
            measuredOuterAlphaRadius;

        if (!std::isfinite(candidate.centerX) ||
            !std::isfinite(candidate.centerY) ||
            !std::isfinite(candidate.radius) || candidate.radius <= 0.0)
            return false;

        output = candidate;
        return true;
    }
    // Expanded gameplay radar: anchor and size the disc from the complete
    // bigmap rectangle, then apply small alignment corrections based on the
    // observed in-game placement. The artwork remains a true pixel-space circle.
    inline constexpr double kExpandedRadarVerticalOffsetRatio = 0.012;
    inline bool BuildExpandedRadarArtworkLayout(
        double viewportWidth, double viewportHeight,
        double maskX, double maskY, double maskWidth, double maskHeight,
        double measuredOuterAlphaRadius, RadarArtworkLayout& output) noexcept
    {
        if (!std::isfinite(viewportWidth) || !std::isfinite(viewportHeight) ||
            !std::isfinite(maskX) || !std::isfinite(maskY) ||
            !std::isfinite(maskWidth) || !std::isfinite(maskHeight) ||
            !std::isfinite(measuredOuterAlphaRadius) ||
            viewportWidth <= 0.0 || viewportHeight <= 0.0 ||
            maskWidth <= 0.0 || maskHeight <= 0.0 ||
            measuredOuterAlphaRadius <= 0.0 || measuredOuterAlphaRadius > 1.0)
            return false;

        const double boundsWidth = maskWidth * viewportWidth;
        const double boundsHeight = maskHeight * viewportHeight;
        const double circleDiameter = std::min(boundsWidth, boundsHeight);
        if (!std::isfinite(circleDiameter) || circleDiameter <= 0.0)
            return false;

        RadarArtworkLayout candidate{};
        candidate.radius = circleDiameter * 0.5 / measuredOuterAlphaRadius;
        // The visible expanded map reaches the left edge of the viewport.
        // Anchor the disc's leftmost pixel to that same edge at every aspect ratio.
        candidate.centerX = candidate.radius;
        candidate.centerY = (1.0 - maskY - maskHeight * 0.5 +
            kExpandedRadarVerticalOffsetRatio) * viewportHeight;

        if (!std::isfinite(candidate.centerX) ||
            !std::isfinite(candidate.centerY) ||
            !std::isfinite(candidate.radius) || candidate.radius <= 0.0)
            return false;

        output = candidate;
        return true;
    }
}
