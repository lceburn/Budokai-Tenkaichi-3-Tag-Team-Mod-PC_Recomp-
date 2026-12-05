# Online custom rush rules profile

Shared BT4 custom fighters could freeze combat during rush supers or ultimates while sockets, camera cycling and the pause menu remained responsive. The room installer serialized the package rules profile into warrior.txt, but the production registry reads that field from mod.txt. Room fighters consequently used BT3 parameter layouts. With the supplied King Vegeta Orga Blaster ultimate, the BT3 interpretation queued an unexpected partner model (character zero); the rush never acknowledged it and the loading stop remained active.

The installer now writes the checked per-form profile to mod.txt for both recipe-rebuilt and full-file packages. It preserves explicit BT3 profiles and does not modify saved libraries, generated resources, camera policy, or wire format. New room registration applies the correction; character regeneration is not required.

Validation:

- A production-registry sanitizer regression fails before the fix and passes afterward for both BT3 and BT4 package profiles, including the gameplay profile lookup and room removal.
- Two Windows socket clients reproduced the unpatched stall in Quick Test gauntlet with the supplied saved fighter. With the fix, both copies completed two rushes, returned from the match and cleaned up their temporary registry.
- Forced full-file fallback at host speed 114%, with delayed inputs and rollback, completed on both copies without reported desync. Saved libraries remained byte-identical.
- The same rush in a Blast 2 slot completed on both copies with authored cameras and normal cleanup. The override-on attempt hit the existing authored-camera fixture assertion; it was not counted as a passing camera check or as a simulation-freeze reproduction.

These are paired processes on one Windows machine using the real room, transfer and socket paths, not a two-computer LAN measurement. No dedicated-server work is included.

The network regression is case 13 in port/tests/tag_online_runtime.py. Use a party room with one gauntlet round (party mode 3), the custom host fighter, BT3_TAG_TEST_MODE_RUSH=1 and BT3_TAG_SPECIAL_SLOT=4; slot 2 exercises a corresponding Blast 2 test fighter. Case 13 checks native rush completion before aborting the test match for normal room cleanup. Asset-based tests require locally imported game data, which is not checked into the repository.
