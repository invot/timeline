#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace ioline::branding
{
// Approved ioline mark, matching Assets/icon.svg. Parsed once for all paint calls.
inline void drawLogoMark (juce::Graphics& g, juce::Rectangle<float> bounds)
{
    static constexpr char svg[] = R"ioline(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 30 30" color="#6cb6ff" role="img" aria-label="timeline"><rect x=".6" y=".6" width="28.8" height="28.8" rx="8" fill="#26262a" stroke="#6cb6ff" stroke-opacity=".85" stroke-width="1.2"/><path d="M5.5 15h19" fill="none" stroke="#6cb6ff" stroke-width="1.6" stroke-linecap="round"/><g fill="#6cb6ff"><circle cx="8" cy="15" r="1.9"/><circle cx="15" cy="15" r="1.9"/><circle cx="22" cy="15" r="1.9"/></g></svg>)ioline";
    static const auto drawable = juce::Drawable::createFromImageData (svg, sizeof (svg) - 1);
    if (drawable != nullptr)
        drawable->drawWithin (g, bounds, juce::RectanglePlacement::stretchToFit, 1.0f);
}
} // namespace ioline::branding
