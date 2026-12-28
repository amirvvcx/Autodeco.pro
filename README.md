# AutoDecor Pro — Geode project

This archive is a source project, not a precompiled `.geode` binary.

## Important implementation boundary
The preset library contains 105 data-driven decoration recipes in five categories. The recipes use semantic roles (`corner-accent`, `edge-detail`, `inner-detail`, `outer-detail`) rather than fabricated Geometry Dash object IDs. Geometry Dash object IDs and sprite keys must be verified against the target 2.2 build before enabling placement. The current Apply action deliberately validates selection only at the UI level and explains this mapping requirement; it does not insert guessed objects into a level.

This is intentional: blindly spawning unknown object IDs can corrupt a level or place invisible/wrong objects. The editor button and preset browser are provided as the project foundation. Check the current Geode SDK/API compatibility before treating the source as production-ready.

## Build
Push the folder to a GitHub repository, then open Actions and run **Build AutoDecor Pro**. The workflow builds Windows x64 and Android 64-bit artifacts using the official `geode-sdk/build-geode-mod` action. Geometry Dash Android users commonly need Android64; use Android32 instead if the device/loader is 32-bit.

## Customize presets
Edit `resources/presets.json`. Each preset has an `id`, `name`, `category`, `description`, and `recipe.parts`. Map each semantic `role` to a real object ID after checking it in the editor/object database. Offsets are relative to the selected bounds; `z` and `color` are intended placement metadata.

## SDK references
- https://github.com/geode-sdk/build-geode-mod
- https://github.com/geode-sdk/docs
