# Meth Distribution - Walter White Mod

**v1.0.1 | GTA6 story mode | Windows x64 | ViceHook 0.16.0**

Drive the 1978 Journey, park to cook a batch and find a busy street to sell it. Customers walk up to either side of the RV. Each region has its own prices and rival gangs.

## Installation

1. Back up your story save and close the game. The wallet integration targets game build 1.0.2.1.
2. Install [ViceHook](https://github.com/0x000NULL/vicehook) separately and enable its overlay.
3. Download the [release ZIP](https://github.com/KingofKFCJamal/MethDistribution-GTA6/releases/latest) and copy the ASI, INI and three WAV files into the mods folder beside ViceHook.dll. Keep your existing INI when upgrading.

## Controls

| Key | Action |
| --- | --- |
| M | Start or stop service from the Journey driver seat. Wait five seconds before restarting. |
| R | Refuel while stopped within 10 meters of a station or pump. |
| Insert | Reload plugins after changing settings. This resets session progress. |

Stay parked for three seconds to start cooking. Moving interrupts the 45-second cook. Each batch has ten units. Look for pedestrians within 25 meters and watch the pager for police, rivals and market changes.

The first sale of the session starts a 90-150 second rival timer. Changing regions preserves the countdown and selects the new local crew. Each eligible check has a 30% chance of dispatching crews. Every ten confirmed session sales increases the response size up to five crews.

Set PoliceStarScaling=0 in MethDistribution.ini to keep police requests at one star. Existing wanted levels are never reduced. The default is 1, which adds a star every ten sales up to five.

## Building and testing

Run build.cmd with Visual Studio x64 C++ tools to run the rules tests and build build/MethDistribution.asi with the bundled SDK. See [gameplay notes](README.txt) for settings and limitations. The latest gauge and encounter changes still need in-game verification.

See [port credits](LICENSE.port) and [third-party notices](LICENSES) for Kerosene, worldsmith, ViceHook and related contributions.


## Image Dump

<img width="3440" height="1440" alt="vodka_AQtAAhEgwC" src="https://github.com/user-attachments/assets/d4bb5d27-3023-43b2-9275-91739b9a2ad3" />
<img width="3440" height="1440" alt="vodka_4oPQKPVayg" src="https://github.com/user-attachments/assets/af7c707c-46ce-4023-87a1-aef0c97d4cbd" />
