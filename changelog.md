# Smart BPM Trigger Changelog
## v1.3.0 (2026-11-28)
- Ported to Geometry Dash v2.209 / Geode SDK v6.0.0
- Moved level storage to "Level Storage API" by Alphalaneous
- Temporarily moved the settings button to the top of the editor to accomodate the new editor UI

## v1.2.4 (2026-02-27)
- Fixed setting change events

## v1.2.3 (2026-02-18)
- Fixed a bug where the "Snap Object" and "Create Loop" buttons in the settings popup would crash the game (Reported by [fracturedgalaxy](user:17217338))

## v1.2.2 (2026-02-14)
- Ported to Geometry Dash v2.208 / Geode SDK v5.0.0

## v1.2.1 (2025-08-15)
- Fixed some textboxes not respecting their maximum values
- Repositioned the "Save" and "Reset" buttons in the BPM trigger color popup

## v1.2.0 (2025-08-14)
- Switched to "Good Grid" for grid line drawing
- Revamped the BPM trigger color popup
- Added the ability to change color settings in the Smart BPM Trigger popup
- Added decimal support to the BPM spawn loop input ([#1](https://github.com/hiimjasmine00/SmartBPMTrigger/issues/1))

## v1.1.6 (2025-08-04)
- Added compatibility with the mod "Good Grid" by Alphalaneous

## v1.1.5 (2025-06-23)
- Ported to Geode v4.6.1

## v1.1.4 (2025-04-27)
- Fixed a bug where changing the green guideline width would sometimes change the swipe selection width

## v1.1.3 (2025-04-22)
- Fixed a rare crash when opening levels
- Added a gallery to the mod's about page

## v1.1.2 (2025-04-13)
- Allowed changing of existing BPM trigger colors via default settings, as long as they were not manually set
- Added an option in the BPM trigger settings to turn off smart guidelines
- Added arrows to the BPM spawn loop creator to increase/decrease the BPM

## v1.1.1 (2025-04-12)
- Fixed a bug where closing a color editor would crash the game

## v1.1.0 (2025-04-12)
- Added individual BPM/BPB guideline color and width customization
- Added orange/yellow/green guideline color and width customization
- Increased width limit from 2 to 5
- Replaced the snap to guideline button with a mod settings button (Suggested by [IOMAN](user:8265048))
- Added filters to the snap to guideline button (Suggested by [IOMAN](user:8265048))
- Added an option to distribute snapped objects across guidelines (Suggested by [Ishigiru](user:9757549))
- Added a BPM spawn loop creator to spawn triggers in a rate of beats per minute (Suggested by [Brift](user:14114548))

## v1.0.0 (2025-02-18)
- Initial release
