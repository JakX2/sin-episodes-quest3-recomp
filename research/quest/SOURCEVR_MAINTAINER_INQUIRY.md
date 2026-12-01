# SourceVR maintainer inquiry (revised draft, not sent)

Hi, I'm working on reconstructing SiN Episodes: Emergence's gameplay into a Source SDK 2013-based game module, with the goal of running the original campaign on ARM64 Android and Quest 3 using players' own retail assets.

We understand that SourceVR's current public mod workflow supports content mods, not custom game code. Is there a supported or planned way to integrate an independently built ARM64 client/server game module based on SDK 2013?

- Which singleplayer SDK/header revision and game-module ABI would you recommend targeting?
- SourceVR 0.5.5 included an Entropy: Zero native profile. How were its game modules built and integrated? Is there a supported workflow for another independently built SDK-based game, or would collaboration with the port maintainers be required?
- What authorization or upstream permissions would be required? We do not assume the maintainer owns or can license the underlying engine.

Our archived 0.5.5 research indicates VClient017 and ServerGameDLL010; we know this does not establish a compatible SDK build or supported custom loading. We would not redistribute proprietary engine/game binaries or assets. Happy to share our independently authored gameplay reconstruction and test results.

Project: https://github.com/JakX2/sin-episodes-quest3-recomp

Not sent. No permission, access or maintainer response is assumed.
