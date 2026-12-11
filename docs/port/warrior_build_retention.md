# Build-file retention

The creator keeps the three newest completed native save backups in
`gamedata/.warrior-builds`. Opening the creator or completing a save prunes older
successful `native-<number>` transactions, identified by their completion marker.
Incomplete/failed saves are retained for recovery. Cleanup never enters the
playable `mods` library and refuses linked job directories or linked descendants.

New native preview files are removed after their view is released (cache eviction
or preview stop). Successful creation/edit staging is removed after publication.
Unrecognized older staging folders are not automatically erased. Cleanup is
best effort: locked files cannot cause a character save to fail.

Validation: the native publication/rollback regression executable passes on
Windows and under Linux ASan/UBSan, including retention, incomplete-job protection,
outside-root refusal and link refusal (when the platform permits link creation).
The modified creator passes Windows cross-compiler syntax checking. This is not
yet packaged or published to the launcher.
