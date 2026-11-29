The Moves page now has separate **Charging aura** and **Charging body animation** selectors. Charging aura chooses the effect surrounding the fighter while holding L2. Charging body animation chooses the start, loop and full-power body motion. Ki blasts continues to choose Triangle projectile effects; Ki animations chooses the throwing motion. Aura Source continues to choose the model aura preset independently.

The existing bottom help panel now explains each exposed Moves selection while it is highlighted, and repeats the explanation in its donor picker. Stats and Stance also have help. No additional dialog or confirmation step is introduced.

Charging aura set to Default follows Melee moves, then Body, independently of Ki blasts. The native builder copies only common effect entry 2 and its manager-presence bit. Projectile resources, technique effects, camera tracks, transformation effects and the model aura preset are preserved. Aura colour remains the existing shared tint override.

Generated-resource marker 52 allows an existing saved warrior to refresh with Save all while retaining its recipe, identity and form links. Old saves with a non-default Ki blasts donor now use the Melee moves charging aura after refresh unless Charging aura is explicitly selected. To keep their previous L2 look, choose their former Ki blasts donor under Charging aura.
