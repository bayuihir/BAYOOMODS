# Changelog

## Unreleased — 2026-12-13

### Added

- Dark Modern Teal theme and theme selector, plus Classic Dark, Midnight Plum, and OLED Black presets.
- Draggable floating menu toggle, display controls, tab visibility controls, and an AI & MCP configuration panel.
- Class Browser split layout and clipped, horizontally scrollable class rows.
- Object inspection table with filtering, inline editing for common field types, enum selection, and an `All` action.
- Indonesian, English, and Vietnamese translations for the main navigation and selected inspector controls.
- Log breadcrumbs for class selection and Runtime Inspector method loading.

### Changed

- Rebranded the app as **BAYOO BY CODEX** and the native library as `libbayo.so`.
- Apply UI scaling from an unscaled theme style and keep scrollbars at a visible minimum size.
- Apply the FPS cap in the render loop and add a setting to hide the FPS counter.
- Show the Runtime Inspector beside the class list in split mode or below it otherwise.

### Fixed

- Attach the render thread to the IL2CPP domain before Runtime Inspector reflection calls.
- Guard reflection wrappers against missing APIs, null domains, classes, fields, and method metadata.
- Prevent an unmatched Dear ImGui ID pop when opening the Runtime Inspector.
- Avoid dereferencing a missing `Assembly-CSharp` image or an empty IL2CPP image list.

