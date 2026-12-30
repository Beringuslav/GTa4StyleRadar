# Project Working Rules

These rules are persistent project requirements. They remain in force throughout GTa4StyleRadar development and may only be expanded or clarified; they are not temporary preferences for a single task.

## Development and verification

- Work on the existing `main` branch. Do not create additional branches, force-push, or reset project history.
- Keep the code correct and review changes before committing.
- Run one GitHub Actions workflow at a time. After each commit, inspect its run and job steps.
- A failed or red workflow is a blocking issue: diagnose the actual failure, fix it, and obtain a successful green run before making unrelated changes.
- A successful build alone is not sufficient. Relevant automated tests and checks must also pass.
- Do not report implementation or runtime behavior as complete unless it is actually implemented and verified.
- Continue development until the project is ready for an honest in-game test. Automated CI success must not be presented as proof of in-game correctness.

## Sources, licensing, and safety

- Base technical work on reliable, public sources: official SDKs and API documentation, Microsoft documentation, public native catalogues, and relevant community/forum research whose claims can be checked.
- Before a substantive implementation change, identify the project or technical work being used as its basis and obtain the user's approval when the basis has not already been approved.
- Do not use leaked GTA V builds, leaked game source/assets, or other material whose use could expose the user to legal or account risk.
- Do not copy third-party mod code or binaries without an explicitly acceptable license and permission. Comparative study of public behavior or documented concepts does not authorize copying implementation code.
- Do not invent memory offsets, signatures, native hashes, interfaces, or compatibility guarantees. Mark unresolved findings as unresolved and seek evidence.

## Repository documentation and privacy

- Record important project decisions, verified findings, source references, and implementation constraints in the repository as work progresses. Conversation history is not the sole record.
- Keep all private local locations out of public project documentation, commits, issues, and other shared artifacts. This includes drive letters, local folder structures, and personal machine paths.
- Before committing, inspect changed files for accidental disclosure of private paths or other private information.

## Original GTA V behavior

- Prefer original GTA V mechanisms wherever they can be used reliably and safely.
- This applies not only to obtaining health, armor, special-ability, and underwater-air values, but also to rendering and updating their HUD bars. Investigate and preserve the original Scaleform/HUD update and rendering mechanisms where feasible; do not assume that reading game values and drawing replacement bars in a separate renderer is an equivalent implementation.
- Preserve original radar behavior and components wherever possible, including map tiles, blips, GPS, markers, rotation, zoom, interiors, and vehicle/flight/swimming behavior.
- Do not hide or replace original HUD elements until the replacement is implemented, integrated, and verified. Do not use placeholder or no-op behavior to claim a feature exists.
- Keep the pause map unchanged.
- The whole-radar Bottom/Top positioning option is deliberately deferred until the final stage of the project. It must not block current work and must eventually move the complete gameplay radar, not merely the status ring.

## Testing boundary

- Until the user performs the in-game test, continue source research, implementation, automated tests, and CI verification.
- Clearly distinguish documented behavior, source-level implementation, automated test coverage, and behavior that still requires in-game verification.
