# Changelog

Date: 2026-02-28

## 2026-03-03

- MainWindow: fixed animation playback bug where the last frame would overwrite all others and playback appeared as a single static frame.  Separated frame-display logic into new `displayFrame()` helper, added `m_isPlaying` flag to suppress frame-saving during preview, and adjusted the play timer to properly reset and advance frames.  Also added debug logging in `saveCurrentFrame()` to help diagnose playback/save interactions.


## Summary
Implemented a set of bug fixes and performance/behavior improvements requested by the user.

## Changes

- PixelCanvas: added destructor to properly delete dynamic `Layer*` objects and prevent memory leaks.
  - Files: [pixelcanvas.h](pixelcanvas.h), [pixelcanvas.cpp](pixelcanvas.cpp)
- PixelCanvas: optimized `fillArea` flood-fill to check neighbor pixel color before pushing to the stack, reducing redundant operations and stack growth.
  - File: [pixelcanvas.cpp](pixelcanvas.cpp)
- ColorPalette: replaced `std::sqrt`/`std::pow` distance computation with integer squared-distance (`dr*dr + dg*dg + db*db`) for faster nearest-color lookup.
  - File: [colorpalette.cpp](colorpalette.cpp)
- Layer: added an early return in `resize` when image already matches the requested size to avoid inadvertent clearing of image data.
  - File: [layer.cpp](layer.cpp)
- MainWindow: moved the playback `QTimer` from a static local to a `MainWindow` member (`m_playTimer`) and added `m_playFrameIndex` to avoid cross-window timer sharing; added initialization and cleanup in ctor/dtor.
  - Files: [mainwindow.h](mainwindow.h), [mainwindow.cpp](mainwindow.cpp)
- AnimationTimeline: added a thumbnail cache (`m_thumbnails`) to avoid repeated scaling inside `paintEvent`, improving UI redraw performance.
  - Files: [animationtimeline.h](animationtimeline.h), [animationtimeline.cpp](animationtimeline.cpp)
- MainWindow: removed hard-coded `*16` multiplier when saving PNGs so images are saved at their actual resolution; retained optional scaling on load for very large images.
  - File: [mainwindow.cpp](mainwindow.cpp)
- MainWindow: added `nullptr` checks for `m_timeline` where appropriate to prevent crashes when running in StaticImage mode.
  - File: [mainwindow.cpp](mainwindow.cpp)

## Notes
- Please rebuild the project to pick up the changes.
- I can run a quick build and smoke test if you'd like—shall I?
