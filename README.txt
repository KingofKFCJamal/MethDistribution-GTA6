Meth Distribution - Walter White Mod
ViceHook 0.16.0 x64. The cash adapter checks the 1.0.2.1 game image.
Copy MethDistribution.asi, MethDistribution.ini and the three MethDistribution WAV files into the runner's mods folder to install.
Press M as the driver of a '78 Journey. Press M again to stop the service.
Hold still for 3 seconds to begin. Moving cancels cooking. Police may respond during cooking (20% chance, 18-41 seconds) or after any sale (20% chance, 60-second cooldown). Move 150 m after a sale alert. Starting 90-150 seconds after the first confirmed sale of the session, there is a 30% chance that a rival crew will arrive. Changing regions keeps the same countdown and selects the new local crew. The game checks again every 30-60 seconds while you sell, until an encounter begins.
The seven price zones use approximate landmark centers and themed crews.
Inventory resets when the plugin reloads or the game closes. Unconfirmed wallet transactions suspend sales.
Roof smoke is projected during cooking only. It does not change engine health. Foreground geometry may not occlude the overlay. Ending service shows actual cash and sales for 5.5 seconds.
Build with Visual Studio x64 C++ tools using build.cmd. Set VICEHOOK_SDK
to the SDK directory if outside the original tools tree. Tests run before linking.
Runtime validation pending. Check M outside the Journey, cooking interruption,
smoke removal, window alignment, cash, alerts, rival arrival and reload.
The HUD counts confirmed sales and cash for this service session. Only existing pedestrians within 25 m of the parked RV can approach. The nearest eligible pedestrian walks up first. If nobody qualifies, the service waits. Customers are never spawned. The handoff uses arm IK without a cash prop.

Customers use the nearer side. Confirmed buyers walk away before starting Stand Smoke, at least 5 m from the handoff and 6 m from the RV.

Police and rival pager alerts appear in the upper-left corner. Red arrows mark living spawned rivals up to 80 m away. After ending a session, wait 5 seconds to restart with M.


Rival crews use 42 vehicles. Each selection has a two-thirds chance of drawing from six regional favorites and a one-third chance of drawing from the full pool. Consecutive picks never repeat. See fleet.h for the regional lists.

Every 10 confirmed sales in a session increases the target wanted level and crew count by one, from 1 to 5. Each milestone allows a new random encounter in the same region. The game may limit stars, road positions or seats. Two-person crews use regional models and arrive in waves 3.5 seconds apart. Leaving the region cancels pending reinforcements.
Base prices by region are Beach $300, City $255, South $195, Keys $225, West $165, North $120 and County $180.

Each approaching customer offers a random whole-dollar price within 20% of the current local price. The HUD shows the range while waiting and the fixed offer during the approach and payment.

Each sale cuts the regional midpoint by 8% of its original base. One step recovers each minute without a sale there. At 10 outstanding sales, leave the region before returning. Prices persist across service toggles until plugin reload. Pager updates at 1, 5 and 10 steps. Police within 20 m during cooking trigger immediate heat once per cook, even during the random alert cooldown.

Police alerts use alternating high beeps, rival crews use low descending pulses and market updates use a softer bell. Keep the WAV files beside ViceHook.dll. Edit MethDistribution.ini in mods and reload with Insert. Reloading resets session progress. Set MarketSaturation=0 for stable regional midpoints without saturation, recovery, forced market moves or market notifications. PoliceProximity=0 disables close-range detection only. PagerSounds=0 mutes all three sounds without hiding the pager.

During relocation the HUD shows the closest neighboring region and straight-line distance to its border. Police relocation still measures 150 m from the sale point independently.
Relocation=0 disables forced moves from police and market saturation, border guidance and relocation pager alerts. Random police heat and earlier market price alerts remain independent. With saturation on, the midpoint bottoms out at 20% of the regional base and sales continue.
Journey fuel gauge appears at bottom right while driving, including outside service. Stop within 10 m of a pump or mapped gas station and press R. The gauge reads the game tank, warns at 20% and 10%, and confirms the refill from a fresh reading.

PoliceStarScaling=1 increases the requested wanted level every ten session sales. Set it to 0 to request one star without lowering an existing wanted level. Crew scaling remains independent. The rival timer persists across region changes until service ends.
