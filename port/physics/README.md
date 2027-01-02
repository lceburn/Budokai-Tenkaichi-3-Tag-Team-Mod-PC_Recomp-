# Visual active ragdolls

Adapted from [Tehmufti's beta 8 physics](https://github.com/tehmufti/Budokai-Tenkaichi-3-Tag-Team-Mod-PC_Recomp-/tree/v0.1.0-beta.8/port/physics). This adaptation uses the native draw hook in port/src/gs/active_ragdolls.c. It temporarily poses the rendered skeleton and restores the original matrices after drawing. Stumbling and stamina exhaustion are disabled. Keep the solver local to presentation and out of rollback replay, hit detection and gameplay RNG.

Enable Active Ragdolls under F1 > Mod Settings > Combat. The default is off. Each client can choose its own intensity.

## Windows x64

From this directory with the MuJoCo 3.3.7 Windows x64 package and a matching compiler, run

    python build.py --mujoco PATH_TO_MUJOCO --output ../build/physics

Alternatively, with MinGW and the extracted wheel package in $MJ, run

    x86_64-w64-mingw32-g++-posix -std=c++20 -O2 -shared -static -I"$MJ/include" game/physics.cpp "$MJ/mujoco.dll" -o ../build/physics/ImpactPhysics.dll

Distribute ImpactPhysics.dll and the matching mujoco.dll in physics beside the game executable. Include the licenses directory with both notices. The dedicated simulation itself needs no solver.
