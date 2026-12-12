# CTR Run

**CTR Run → New Run** starts a 20-race solo campaign. Pick a racer and engine in the Arcade character selector. Every race lasts one lap, and you start at the back. The campaign draws 16 regular courses without repeats and reserves Oxide Station for four one-on-one boss fights. A win opens the Wumpa Shop between races. Winning race 20 clears the campaign and opens the results.

| Race | Oxide Station duel | Target speed and acceleration |
| --- | --- | --- |
| 5 | Nitrous Oxide in his original colors | Final Adventure rematch profile |
| 10 | Red Oxide and red kart | 10% above that profile |
| 15 | Black Oxide and black kart | 20% above that profile |
| 20 | Glowing gold Oxide and kart | 30% above that profile |
| 25 (Endless) | Platinum Relic Oxide and kart with a pulsing glow | 40% above that profile |
| 30 (Endless) | Glowing Rainbow Oxide and kart, cycling through the spectrum | 50% above that profile |

Oxide boost-starts on the first countdown tick. The player starts on green. Each duel uses the final Adventure difficulty profile, Oxide's home navigation path and his checkpoint-based weapon sequence. Platinum launches at 110% of Gold's starting speed, and Rainbow at 120%. Those higher navigation speed caps also apply during the lap. Terrain and weapon hits still affect his actual speed.

Each of the 15 playable racers can earn thirteen permanent skins. Beat Red Oxide on race 10 for red, Black Oxide on race 15 for black, and Gold Oxide on race 20 for glowing gold. In Endless, beat Platinum Oxide on race 25 for **Platinum**, or Rainbow Oxide on race 30 for the cycling **Rainbow** skin. Finish first in **NITR-O-VISION** to earn **NITRO GREEN**, the shade of a Nitro crate. To try it on Hot Air Skyway in race one, choose **CTR Run → Enter Seed** and enter `37`. Win **OLD TIMES** to earn **Timeless**, a grayscale skin for the racer and kart. Win **Boost Pad Party** to earn **Boost Pad**, which applies Papu Pyramid's animated pad texture to the racer and kart. These skins belong to the racer who won. After a **Change Character** purchase, subsequent wins credit the new racer.

Enter seed `111` to play Boost Pad Party on Papu Pyramid in race one.

Earn **Wumpa Fruit** by collecting 1,000 fruit with the same racer across CTR Run races and runs. Track pickups and the fruit from Wumpa crates count even at the carrying limit. Character select shows progress until the skin unlocks. Progress saves when a race ends or when you leave the run through the menus. Reaching 1,000 saves the unlock immediately.

Cross **100,000 run points** for **Wireframe** with cyan edges, **150,000** for **Nebula** with blue clouds and bright stars, and **200,000** for **Textureless** with smooth shaded surfaces. These three skins apply to the racer and kart, including the wheels. **Invisible** unlocks at **300,000** and hides the racer while the kart stays visible. Each skin belongs to the racer who crossed its threshold.

In CTR Run character select, use **L2/R2** on DualSense or **Left Ctrl/Right Ctrl** on keyboard to preview the highlighted racer's skins. **Original** and **Ghost** are available from the start. Ghost makes the full racer, kart and wheels translucent. Confirm to equip the skin. Each racer remembers their selection. The collection and equipped colors are stored in **ctr-run-skins.dat** beside the executable, independently of run checkpoints and Adventure saves.

After beating Gold Oxide, press **Cross** on **Campaign Clear** to visit the Wumpa Shop and continue into **Endless at race 21**. Your racer, engine, seed, upgrades, Wumpa bank and stats carry over. Press **Triangle** there to save race 21 for later. Endless draws from all 18 tracks and schedules one-on-one Oxide Station duels on races 25 and 30. Race 31 returns to the normal Endless schedule. A finish outside first place costs an Extra Life or ends the run. An Extra Life retries the same stage in Campaign and advances to the next race in Endless.

Choose **CTR Run → Enter Seed** to replay a campaign from its decimal seed (0 through 4294967295). Type the digits on a keyboard or use the D-pad and Cross on the on-screen keypad. Square or Backspace deletes the last digit. Select **OK**, press Options, or press Enter to continue to character and engine selection.

**Enter Seed** runs and launches with an explicit command-line seed are unranked throughout Campaign and Endless. A ranked campaign clear can earn a Campaign record. When that run ends in Endless, its total wins and winning time, including the campaign, compete on the Endless board. Daily Run retains its daily schedule and shared board. Older Campaign and Endless checkpoints resume in their saved format.

The Wumpa Shop shows the upcoming stage, including scheduled bosses and retries. **Resume Run** shows the format and saved race.

Everyone waits for green in races 1 and 2. In race 3, the four CPUs at the front of the grid launch on the first frame the countdown advances. The rear three wait for green. From race 4 onward, the front four keep that start and the rear three launch when the first red light comes on, one countdown beat later. In a Penguin Yay One duel, Penta uses the front group's timing. Every early starter gets a start boost and moves at the CPU speed cap on its launch frame. The player and race clock start on green.

Starting in race 3, every opponent gains three native AI units of target speed and three units of acceleration, including acceleration under boost. This is a flat bonus on top of the existing difficulty progression. Terrain, item penalties and speed limits still apply.

The local and daily high-score boards show the saved racer's portrait and initials alongside wins and total winning time. Campaign and Endless also show run points for new local records. Older records show a dash in that column. Use D-pad Left or Right to switch between records 1–5 and 6–10. A new local record opens on its own page.

At the end of a run, **Run Seed** appears under **Game Over** on every results page. You can also read it while entering high-score initials. The results show races entered and won, racer, final track and placement, recorded race time, longest combo, and every upgrade and stack earned. **Longest Combo** counts scoring actions in your best streak across the run. Use Left and Right to page through the results.

## Run points

| Action | Points |
| --- | ---: |
| Win a race | +10,000 |
| Hit a rival with an item | +1,000 per rival hit |
| Finish without taking damage or needing rescue | +3,000 |
| Pick up loose Wumpa | +200 per pickup |
| Break a Wumpa crate | +600 per crate |
| Squash a rival | +250 per rival squashed |
| Drive over a boost pad | +50 per contact |
| Land a powerslide boost | +50 per successful boost |
| Start-line boost | +50 Basic or +100 Full |
| Land a jump | +50 at 640 ms, +75 at 960 ms and +100 at 1,440 ms |

Points appear in orange above your kart for one second. Three awards within three seconds start a **COMBO**. The combo count and points are orange at 3–9, red at 10–19, pink at 20–29, bright purple at 30–39, green at 40–49, and flash rainbow at 50 or more. Your exhaust particles and boost flames match that color while the combo popup is active. Every award within three seconds of the previous one adds to the count and total. The popup stays visible for up to 2.2 seconds after each award, and the streak resets after three seconds without an award. Regular, super and Boost Pad Party pads all award points once per continuous contact. Falling preserves your accumulated points. Results, Campaign Clear and Game Over show the run total. Resuming a mid-race save from the grid keeps completed races' points. Checkpoints created before scoring start at zero points.

## Build and launch

Build for Win32 using the existing MSVC build process or the `windows-msvc-x86` CMake presets. Put your own NTSC-U image at `assets/ctr-u.bin` relative to the executable and launch without arguments to use the main menu. On DualSense, use the D-pad to choose and Cross to confirm. Triangle or Square goes back. Options pauses during a race.

- **Status** shows the Wumpa bank, featured rivals, difficulty, owned upgrades and combined effects.
- **CTR Run → Daily Run** opens the shared top ten for the current UTC day. Confirm to race the daily seed. Each race number has the same track and scheduled event for everyone. Finish and post your initials before midnight UTC, when the board and seed rotate. Daily attempts use a single session. [Host and connect the leaderboard](../leaderboard/README.md)
- In character select, use **L1/R1** on DualSense or **Left Shift/Right Shift** on keyboard to cycle **Stock**, **Speed**, **Balanced**, and **Turning**. Stock uses the racer’s original engine. Other selections change CTR Run’s handling, acceleration and speed profile without changing the racer. The checkpoint preserves the choice.
- The reserve bar beside the powerslide meter fills at five seconds of stored boost. It stays full during Incredibly Gassy.
- **CTR Run → High Scores** shows the ten best local records for each format. L1/R1 switches boards. Campaign **HI-SCORES** ranks by points, then wins and winning time. A ranked campaign with points can qualify even if it ends on the first race. Older entries without recorded points appear below scored entries while space remains. Endless ranks by wins and winning time. A qualifying finish prompts for three initials. Use Left and Right to select a letter, Up and Down to change it, Cross to save, or Triangle to skip. Campaign uses `ctr-run-campaign-scores.dat` and Endless uses `ctr-run-scores.dat`.
- **Save and Quit** in the pause menu checkpoints the current race. Press **Select** in the Wumpa Shop or on the **Extra Life Used** screen to keep your bank and purchases, checkpoint the next race, and return to the main menu. Select is **Create** on DualSense and **Space** on keyboard. **CTR Run → Resume Run** starts the saved race from its grid.
- The game checkpoints an ordinary New Run at each race start. The checkpoint records the racer, current track and event, remaining tracks in the cycle, seed, RNG, wins, recorded stats, upgrade ranks and unspent Wumpa. Resume restarts the race from the grid with the same event. Earlier saves keep their upgrades and start with an empty Wumpa bank.
- There is one checkpoint at `ctr-run.dat` beside the executable. Confirming a racer for a new run replaces it. A loss that ends the run clears it. Adventure memory cards are separate. Saves from the four-race build carry over the current track, wins and upgrades. A save at the old finale advances to another course. Time, hits and rescues are tracked from the new build onward.
- For a seeded campaign launch, use `--ctr-run=12345` with optional `--rogue-character=0` through `14`. The legacy `--rogue-circuit=SEED` developer launcher reproduces the unranked event-test schedules listed below. Both launchers keep the normal checkpoint until you explicitly save.

## Rewards and difficulty

**Results** opens before the Wumpa Shop. Wumpa sources and point awards appear in side-by-side lists, one row at a time. The Wumpa icon marks the amount added to the bank after losses. The right column shows race points and the cumulative run score. Best Combo uses the same tier colors as the in-race popup. Press Cross to reveal the remaining rows or continue to the shop once all rows are visible.

Choose **Reroll Shop** to refresh the offers for 5 Wumpa. Further rerolls in that shop cost 10, 15, 20 Wumpa and so on. The next shop starts at 5 again.

The shop banks the Wumpa held at the finish. Most wins also award five Wumpa for races 1–10 and 10 starting with race 11. Winning an Oxide boss duel awards 30 Wumpa as its win bonus. NITR-O-VISION awards zero win bonus. Rival Bounty adds another five at the finish. Wumpa crates give up to three fruit before upgrades. Unspent Wumpa carry across races within the run. Default prices are 10 for Common, 20 for Uncommon, 35 for Rare, and 50 for Legendary. The shop starts with three different offers. **Add Reward Slot** costs 25, 30, and 35 Wumpa for the three unlocks. Each purchase adds a weighted offer on the spot.

Eight rewards have fixed appearance chances per eligible fresh shop. High Gear, Accel Up and Sharp Steering each have a 50.01% chance in the first shop and 30.39% later. Spare Shield is 50% and 20.29%, Blow Up is 9.01% and 9.39%, Extended Reserves is 8.01% and 8.39%, Half-In-The-Bag is 3.66% and 2.34%, and Mask Up is 10.37% and 5.20%. The shop fills its remaining slots with rarity weights of 8, 4, 2 and 1. Bought one-time rewards and upgrades at their stack limit are ineligible. Rerolls prioritize offers that were absent from the shop being replaced.

| Reward | Rarity | Effect |
| --- | --- | --- |
| Extended Reserves | Common | Adds five percentage points per pick to boost reserves. |
| Three-In-The-Sack | Common | Costs 25 Wumpa. Begin each race with three extra fruit. |
| Start with a Turbo | Common | Begin each race with a Turbo. |
| Loose Juice Boost | Common | Costs 15 Wumpa once per run. Each loose fruit you collect fires a Turbo immediately, including fruit from It's Raining Wumpa. At ten Wumpa you get the juiced Turbo. You keep your held item. |
| Pad Specialist | Common | Adds 15 percentage points per pick to pad reserves. |
| Drift Bank | Common | Adds 10 percentage points per pick to drift and landing reserves. |
| Launch Bank | Common | Adds 15% per pick to starting-line boost reserves. |
| Half-In-The-Bag | Uncommon | Costs 30 Wumpa. Begin each race with five extra fruit. |
| Rival Bounty | Common | Adds 15% boost reserves and five Wumpa per finish, raises CPU difficulty, and advances the rival tier. |
| Technique Boost | Uncommon | Strengthens drift and landing fire up to Sacred Fire. |
| Wumpa Bounty | Uncommon | Each copy gives one Wumpa per credited item hit, up to ten carried fruit. |
| Bounty Boost | Uncommon | Adds 120 boost-reserve units per credited item hit per pick. |
| Big Haul | Uncommon | Each loose fruit pickup awards one extra Wumpa. |
| Wumpa Wallet | Common | Costs 10 Wumpa. Buy once per run to raise the racer's carrying capacity from 10 to 15. All fruit held at the finish goes into the shop bank. Items become juiced at 10 as usual. |
| Double Wumpa | Rare | Costs 35 Wumpa once per run. Each Wumpa crate or loose fruit pickup has a 15% chance to double its yield. The usual carrying limit applies. |
| Wumpa Trail | Common | Costs 10 Wumpa per copy. Adds 10 loose fruit along the track each race, up to five copies for 50 fruit. |
| One More in the Chamber | Uncommon | Costs 20 Wumpa. Each copy adds one timed Turbo to every powerslide. Extra boosts use the third boost's strength. Letting the meter expire ends the chain. |
| Mask Up | Uncommon | Costs 15 Wumpa. Adds two percentage points per copy to the chance of rolling a mask, up to a ten-point bonus. |
| Trap Up | Common | Costs 10 Wumpa. Adds five percentage points per copy to the combined chance of TNT or a beaker, up to a 30-point bonus. |
| Blow Up | Uncommon | Costs 10 Wumpa. Each copy adds five percentage points to the combined chance of bombs or missiles from an item crate, including triple packs. |
| Get Gassy | Uncommon | Costs 10 Wumpa. Each copy adds five percentage points to the chance of Turbo from an item crate. |
| Comeback Turbo | Uncommon | Receive a Turbo if you reach halfway in the bottom half with an empty item slot. |
| Tight Pockets | Uncommon | Keep Wumpa when spun out. |
| Accel Up | Common | Adds 10% to the kart's base engine acceleration per copy. |
| Sharp Steering | Common | Each purchase adds 10% of the kart's base forward turn rate. |
| High Gear | Common | Each copy adds 2% of the kart's base top speed and 5% of its base boost speed caps. |
| Extra Life | Rare | Costs 30 Wumpa. Carry one at a time. A loss spends it. Retry the same stage in Campaign or advance one race in Endless. |
| Change Character | Rare | Costs 30 Wumpa. Choose a racer and engine in the Arcade selector, then return to the same shop. Confirm to pay, or back out for free. Can appear again. |
| A Little Bit Extra | Uncommon | Costs 25 Wumpa. Every item box your kart breaks gives one fruit, up to the usual ten carried. Works with a full item slot and during MASK-OFF. |
| Reserve Insurance | Legendary | Costs 50 Wumpa. Once each race, the first wall hit that would clear your reserves preserves your fire level and one quarter of your reserves. A continuous scrape counts as one hit. |
| ALL IN | Rare | Costs 40 Wumpa to unlock for the run. During a race, click the right stick (R3) or press the right bracket key (`]`) to spend 10 banked Wumpa. Your mask activates or refreshes, boost reserves fill, a Warp Orb launches, and N. Tropy’s Clock hits eligible rivals. Your held item stays in its slot. |
| Lose No Wumpa on Falls | Rare | Keep all Wumpa when rescued. |
| Oversized Items | Rare | Adds 50% to bomb and trap size and hit range. |
| Clean Lap | Rare | Gain reserves at halfway if you have avoided hits and falls. |
| Recovery Turbo | Rare | Costs 30 Wumpa. The first rescue in each race fills an empty item slot with a Turbo. |
| Spare Shield | Uncommon | Costs 5 Wumpa for the first copy, then 10, 15, and 5 more for each additional copy. Each copy absorbs one offensive item or a damaging stage hazard such as Tiger Temple's fire jets. The green bubble pops on a hit and returns if charges remain. All charges refill at the next grid. You can use held items through the bubble and check remaining charges in Pause → Status → Kart Stats and Perks. |

ALL IN is ready for the first race after purchase if you have 10 banked Wumpa. The prompt shows **R3** on a controller or **R Bracket** on a keyboard, flashes orange and white when ready, and turns gray when unavailable. Using it in race 4 makes it available again in race 6. An Extra Life finish counts toward the cooldown. **Pause → Status → Kart Stats and Perks** gives the cooldown or bank requirement. In a saved run, activation immediately checkpoints the payment and cooldown. Resuming starts at the grid with that use already spent.

The opening grid draws from the base roster. A featured rival appears in one third of level 2 grids, two thirds of level 3 grids, and every level 4 grid. At level 4, Oxide takes that spot 1 time in 32. When selecting a racer, the grid excludes that racer. The rival pool contains Ripper Roo, Papu Papu, Komodo Joe, Pinstripe, Fake Crash, Penta Penguin and N. Tropy. The first four use their Adventure AI difficulty parameters and weapons. N. Tropy uses Komodo Joe’s rival profile and weapon pattern. Oxide uses his final Adventure profile and opening boost. His start follows the same race-number rules as the other opponents. Fake Crash has missiles and Nitro. Penta has juiced Turbos.

The regular CPU field starts at the stock Medium blend and moves one twentieth of the way from Easy to Hard after each win. It reaches Hard after 14 wins, or 11 with Rival Bounty. Featured rivals retain their Adventure AI profiles.

Starting with race 11, opponents can take faster routes where the track has a suitable bot navigation link. A race survived with an Extra Life counts toward the ten completed races, including after saving and resuming.

After ten wins, regular opponents check distance, heading and race order before using bombs, missiles or traps. Eligible grids roll independently for Penta Penguin at 35% and Oxide at 15%, so both can appear together at about 5.25%. Each rival keeps a separate weapon script and AI profile.

## Random race events

On a new Campaign grid, the chance of a Regular Race falls by 15 percentage points for each Oxide boss defeated, down to zero. The remaining chance goes to a special event eligible for that track. A scheduled boss takes the entire race slot. An Extra Life retry in Campaign repeats the assigned race.

| Race numbers | Regular Race | Single special event | Combo event | Oxide boss |
| --- | ---: | ---: | ---: | ---: |
| 1–4 | 60% | 40% | 0% | 0% |
| 6–9 | 45% | 55% | 0% | 0% |
| 11–14 | 30% | 70% | 0% | 0% |
| 16–19 | 15% | 65% | 20% | 0% |
| 21–24 | 0% | 60% | 40% | 0% |
| 26–29 and 31 onward | 0% | 25% | 75% | 0% |
| 5, 10, 15, 20, 25 and 30 | 0% | 0% | 0% | 100% |

Daily Run has no scheduled bosses and uses 60% Regular Race and 40% special event throughout. The race intro, Status page and Game Over screen display the race name. To see a Regular Race on Tiny Arena, enter seed `1`. Event rolls use a separate seeded stream from tracks and rewards. If a course cannot place its extra pads for Boost Pad Party, it uses Incredibly Gassy for that grid, or Golden Crates on Turbo Track. After a win, the spectator camera keeps the race's visual effects.

The Combo Event pool pairs seven cosmetic events with seventeen offense and gameplay events, for up to 119 equally weighted pairings. An independent 7% Mirrored Track roll applies to each non-boss Endless race and keeps the cosmetic half if a combo was rolled. This adds up to seven mirrored pairings in Endless. Campaign and Daily Run cannot roll Mirrored Track. Earlier saves with a mirrored race before Endless resume that course with Golden Crates. A track without marked shortcuts omits No Cutting Corners. Slide Coliseum omits Boost Pad Party, Cortex Castle and Hot Air Skyway omit ZERO-G, and Turbo Track omits Incredibly Gassy. A checkpoint saved with ZERO-G on either of those tracks resumes with Incredibly Gassy and keeps any cosmetic combo event. The intro, Status screen and Game Over screen show both event names.

When Disco Night shares a race with NITR-O-VISION, Hopping Mad! or N. BRIO STRIKES BACK, the offense event controls the scenery and Disco Night animates the karts. With OLD TIMES, the grayscale filter stays active and Disco Night's color cycle appears as changes in brightness.

For an individual single event, multiply the single special event percentage by its weight divided by the sum of eligible weights. On Crash Cove, the total is 93 before race 11 and 99 afterward. In Endless, multiply those single event odds by 0.93 to account for Mirrored Track. A specific regular combo pairing has an equal share of the combo chance, with the same 0.93 multiplier in Endless. Mirrored Track takes 7% of the single-event and combo pools in Endless.

Each percentage below is for one named event on a track eligible for both No Cutting Corners and Boost Pad Party. Boss races use their own schedule.

| Single special events with the same odds | 1–4 | 6–9 | 11–14 | 16–19 | 21–24 | 26–29 and 31 onward |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Disco Night, Golden Crates, Incredibly Gassy | 4.30% | 5.91% | 7.07% | 6.57% | 5.64% | 2.35% |
| Item Box Rain, It’s Raining Wumpa, N. BRIO STRIKES BACK, Hopping Mad!, Boost Pad Party | 2.58% | 3.55% | 4.24% | 3.94% | 3.38% | 1.41% |
| NITR-O-VISION, OLD TIMES, *Big Heads, Tiny Karts*, What Are You Looking At?, No Cutting Corners | 1.72% | 2.37% | 2.83% | 2.63% | 2.25% | 0.94% |
| The Sweats | 0.00% | 0.00% | 2.83% | 2.63% | 2.25% | 0.94% |
| Mirror Match, Penguin Yay One, MASK-OFF, Low Poly Prix | 0.86% | 1.18% | 1.41% | 1.31% | 1.13% | 0.47% |
| Oxide’s Calling Card | 0.00% | 0.00% | 1.41% | 1.31% | 1.13% | 0.47% |
| SMOOVE OFF, THE WORLD IS REVOLVING, PEEK-A-BOO, NOT A GROWER, ZERO-G | 0.43% | 0.59% | 0.71% | 0.66% | 0.56% | 0.23% |
| Mirrored Track (single event) | 0% | 0% | 0% | 0% | 4.20% | 1.75% |

| Special event | Relative weight | Effect | Test seed |
| --- | --- | --- | --- |
| SMOOVE OFF | 1 | Every racer has a small head and an oversized kart. | Enter Seed `106` |
| THE WORLD IS REVOLVING | 1 | Every racer and kart rotates three times per second while steering, camera, and item aim follow the usual race direction. | Enter Seed `100` |
| PEEK-A-BOO | 1 | Every racer has the Invisibility power-up for the race. Wumpa crates and item boxes are hidden and still break on contact. | Enter Seed `16` |
| NOT A GROWER | 1 | Every racer, kart, and set of wheels renders at 25% scale. | Enter Seed `96` |
| ZERO-G (Moon Karts) | 1 | All racers use Oxide Station's low gravity, 41% of normal, across the entire track. Excludes Cortex Castle and Hot Air Skyway, including combo events. | Enter Seed `901` |
| Mirror Match | 2 | All seven opponents use your selected racer. | `170` |
| Penguin Yay One | 2 | Race Penta Penguin one-on-one. He starts at maximum difficulty, holds a faster pace and uses juiced Turbos. | `208` |
| Disco Night | 10 | The road, sky and scenery cycle through the same hues as your kart. One full cycle takes 5.12 seconds of race time. Opponents keep their own color offsets, and characters, pickups and the HUD keep their normal colors. | `31` (Cortex Castle) |
| Mirrored Track | 7% in Endless | Uses High Octane's Mirror Mode projection and input handling on the selected retail course, with a matching minimap. | Resume in Endless |
| Incredibly Gassy | 10 | Gives the player and CPU unlimited Sacred Fire boost while driving. Excludes Turbo Track, including combo events. A saved Incredibly Gassy race on Turbo Track resumes as Golden Crates. | `19` |
| Golden Crates | 10 | Up to three Wumpa crates turn gold. Each distinct golden crate the player breaks adds 5 Wumpa if they win. | `958` |
| NITR-O-VISION | 4 | The course and every kart's painted panels take on the green of a Nitro crate. Item and Wumpa crates become Nitro, with 12 more spread around the lap. A CPU that touches one consumes it and immediately uses a random race item. The player still sets off an explosion. CPUs are immune to blasts from these track crates. First place unlocks NITRO GREEN for your racer. Finish fruit and Rival Bounty pay out, with zero bonus Wumpa for the win. | `37` (Mystery Caves) |
| Item Box Rain | 6 | Every half second, a box targets a spot 2,560–3,839 track units ahead along a racing line, moving farther if needed to find safe ground. It takes one second to land. Drive through a landed box to start the usual item roulette. A held item stays in your slot. | `109` (Sewer Speedway) |
| It’s Raining Wumpa | 6 | Loose Wumpa fruit falls ahead every half second. Once it lands, the first racer to reach it collects it. Fruit counts toward the kart’s usual 10-fruit limit and finish payout. | `17` (Coco Park) |
| N. BRIO STRIKES BACK | 6 | Red and green beakers rain down ahead of you. Either color can spin out a racer. Red also brings the juiced beaker’s storm cloud on a successful hit. The scenery pulses red and green over a four-second cycle. | Enter Seed `13` (Blizzard Bluff) |
| Hopping Mad! | 6 | The course pulses TNT red every four seconds. Every eight seconds, a TNT crate lands on your kart. Hop three times to shake it off. Only you can take damage from a delivery crate. | `141` (Slide Coliseum) |
| The Sweats | 4 from race 11 | Race three Penta Penguins and four Nitros Oxides, all with their rival abilities. Winning pays 25 extra Wumpa. | `75`, race 11 |
| Boost Pad Party | 6 on tracks with boost pads | Tracks with one to six original pads get nine times their usual total. N. Gin Labs and tracks with more pads get three times their usual total. Extra pads use the track's animated green boost-pad artwork and give players and CPUs the original pad's normal or super boost. Slide Coliseum has no pads and cannot roll this event. | `111` (Coco Park, 27 pads), `1060` (Turbo Track, 90 pads) |
| MASK-OFF | 2 | Driving into an item crate activates or refreshes a mask and rolls an item. Players reroll the held slot, and CPU racers roll and use an item. | `33` |
| Low Poly Prix | 2 | Every racer uses their low-detail racing mesh, even at the starting grid. | `146` |
| OLD TIMES | 4 | The entire race appears in grayscale, including the racers, karts, items, Wumpa and HUD. Every item box gives three bowling bombs to whoever collects it. First place unlocks Timeless for your racer. | `23` |
| Big Heads, Tiny Karts | 4 | Every racer's animated head grows and their kart shrinks. Kart handling, collision sizes and item hit ranges stay at their usual values. | `18` |
| What Are You Looking At? | 4 | Racers face backward as they drive forward. Exhaust smoke and Turbo flames come from the reversed tailpipes. Steering, camera and item aim follow the usual race direction. | `72` (Papu’s Pyramid) |
| No Cutting Corners | 4 on the eleven courses below | A crossed-out Wumpa marks each restricted entrance. Taking one clears the entire shop bank immediately. Fruit on the kart and the usual finish payout still count. | `24` (Roo’s Tubes) |
| Oxide's Calling Card | 2 from race 11 | Oxide joins a full grid with his rival abilities. Reach halfway before him and win to bank 20 extra Wumpa. Missing halfway still allows a normal win. | Seed `147`, race 11 |

Mirror Mode uses the standard course load and reflects the projected world during rendering. The port follows High Octane's [frame render path](https://github.com/Rinnegatamante/Crash-Team-Racing-High-Octane/blob/vita/game/MAIN/MainFrame_RenderFrame.c), [GTE projection](https://github.com/Rinnegatamante/Crash-Team-Racing-High-Octane/blob/vita/platform/native_gte_core.c), and [gamepad mapping](https://github.com/Rinnegatamante/Crash-Team-Racing-High-Octane/blob/vita/game/GAMEPAD.c).

During Low Poly Prix, `LOAD_DriverMPK` also queues the selected racer's multiplayer low-detail model from the disc. CPU models already contain a low-detail mesh. After the usual visibility check, `RogueGame_RacerDrawHeader` selects the animated `_low` mesh for the player and each CPU driver.

Victory Lap is disabled. Existing checkpoints for that event resume as standard races on the same track.

For **OLD TIMES**, enter seed `23` for a first-race test. Check the grid, Wumpa counter and HUD for grayscale. Break an item crate and fire all three bombs. CPU racers can collect and fire the same packs. Held turbo rewards give triple bombs during the event, and ALL IN is unavailable for that race. Finish first, then select the same racer and use L2/R2 to equip Timeless. On an ordinary track, the racer and kart should appear grayscale against the full-color course and HUD.

### No Cutting Corners routes

| Course | Marked shortcuts | First-race seed |
| --- | --- | ---: |
| Dragon Mines | Minecart tunnel, ore bend and final dirt bend | 2784 |
| Blizzard Bluff | Snow cut inside the first hairpin, river jump that bypasses the bridge, snow cut behind the lakeside rock, and both fence jumps beyond the bridge | 75 |
| Crash Cove | Pond jump onto the raised ledge | 456 |
| Tiger Temple | Grass across the first hairpin, jump across the flame tunnel divider and passage behind the stone door | 3155 |
| Roo’s Tubes | Upper dirt cut at the crossover and dirt inside the last turn | 24 |
| Sewer Speedway | High tunnel in the halfpipe | 44 |
| Mystery Caves | Rocky passage after the first turtles | 4585 |
| Cortex Castle | Jump onto the ramp in the final room | 87 |
| Polar Pass | Open-water cut from the launch ramp or either island, and the wall jump after the two seals | 957 |
| Oxide Station | Four signs follow the rising left rail after the small floor pad. Jumping over this rail before the large green boost pad drops you toward the lower tunnel and clears the bank. | 324 |
| Coco Park | Inside lawns on the west and east hairpins | 58 |

A large crossed-out Wumpa floats at the center of each shortcut entrance. The player can pass the sign and stay on the regular course. The penalty line sits inside the shortcut and has a height range to distinguish overlapping roads. Only the human kart’s movement is checked. A mask rescue skips the check. The existing run checkpoint records the emptied bank, and a fresh race resets the warning.

To test with Wumpa already in the bank, start seed `233` for Polar Pass, `401` for Blizzard Bluff or `2450` for Oxide Station. Win the first race and go straight to **Next Race**. The event starts in race two. On Polar Pass, compare following the islands with cutting across the lake. On Blizzard Bluff, compare crossing the wooden bridge with jumping the river. On Oxide Station, take the left rail as Penta does at 0:10 in the [shortcut video](https://www.youtube.com/watch?v=C7htOzRpioQ&t=10s). On a second attempt, stay on the ramp through the large pad and follow the regular route through the lower tunnel to keep the bank.

## Source audit and integration

| Area | Verified source and call flow |
| --- | --- |
| Title and other modes | `MM_MenuProc_Main` in `game/230/MM_MenuFlow.c` dispatches title rows. Its native hook adds the CTR Run row and delegates to `RogueGame_TitleMenu`. `RECTMENU_GetWidth` and `RECTMENU_DrawSelf` render the custom title and pause labels. |
| Character selection | New Run follows `MM_EXIT_ROUTE_CHARACTER_SELECT` through `MM_Title_MenuUpdate`. `MM_Characters_RestoreIDs`, `MM_Characters_MenuProc` and `MM_Characters_DrawWindows` handle the roster, inputs and 3D turnaround. The selector uses a copy of the full one-player roster for CTR Run, and `RogueGame_FinishCharacterSelect` starts the run or returns to its submenu. |
| Adventure initialization | `MM_MenuProc_Main` sets Adventure and opens its new/load menu. `GAMEPROG_NewProfile_InsideAdv` initializes its profile. Garage selection uses `CS_Garage`. `SelectProfile_Finalize` and `QueueLoadTrack_MenuProc` choose and load the Adventure hub. |
| Adventure hub and portals | `MainInit_FinalizeInit` initializes the level. `AH_WarpPad_LInB` configures portals and `AH_WarpPad_ThTick` handles their proximity and load requests. `AH_Door_ThTick` and `LOAD_Hub_Main` manage inter-hub transitions. |
| Loading and roster | `RogueRun_BeginRace` draws from the remaining tracks with the run RNG. `RogueGame_LoadRace` requests a solo arcade load through `MainRaceTrack_RequestLoad`. `MainRaceTrack_StartLoad`, `LOAD_LevelFile` and `LOAD_TenStages` complete the transition. `LOAD_DriverMPK` uses the retail 1P packs and standalone guest kart models in native buffers. |
| Race initialization and results | `MainInit_Drivers` initializes the drivers and AI. `MainGameStart_Initialize` calls `VehBirth_TeleportAll`. `PlayLevel_UpdateLapStats` calls `MainGameEnd_Initialize`, which records the CTR Run result once. `RenderAllHUD` dispatches to `RogueGame_DrawResults` before the stock reward handler. |
| Next race and Adventure return | `RogueGame_NextRace` loads the next course after a reward choice. In Adventure, `AA_EndEvent_DrawMenu`, `UI_RaceEnd_MenuProc` and `MainFreeze_MenuPtrDefault` handle returning through `prevLEV`. `AH_WarpPad_GetSpawnPosRot` resolves the return portal. |
| Bosses | `game/232/AH_Garage.c` selects Adventure boss ID 5 for the final Oxide challenge. `BOTS_RogueSetRivalDifficulty` in `game/BOTS.c` reads that profile. `PickupBots_RogueInit` copies `data.BossWeaponOxide` for the duel. `PickupBots_UpdateBoss` advances the script using Oxide Station's restart-point distances. Guest rivals on other tracks use normalized lap progress. |
| Vehicle and item perks | `VehBirth_TeleportSelf` applies starting items after stock reset. `VehFire_Increment` applies boost perks. `VehStuckProc_MaskGrab_Init` and `VehStuckProc_PlantEaten_Init` handle rescue penalties. `RB_Hazard_HurtDriver` credits item hits. The render queue, hazard collision, `RB_Burst` and `RB_Blowup` apply item size. |
| Status and saves | `MainFreeze_GetMenuPtr` selects CTR Run's pause menu. `RogueRun_EncodeCheckpoint` and `RogueRun_DecodeCheckpoint` handle the versioned slot. Adventure continues to use `AH_SaveObj_ThTick`, `SelectProfile_LoadAdvProfile`, `SelectProfile_SaveAdvProfile` and the native memory card bridge. |

## Integration checks

Use the developer launcher `--rogue-circuit=SEED` for the fixed event and track examples in this table.

| Check | Procedure |
| --- | --- |
| Campaign bosses | Start New Run. Verify a solo, one-lap Oxide Station duel on races 5, 10, 15 and 20. Watch Oxide launch as the countdown starts and switch weapons around the course. Check both Oxide and his kart for original colors on race 5, red on 10, black on 15 and a pulsing gold glow on 20. Compare the player's kart and the track across all four duels. |
| Endless bosses | Save from the shops after races 24 and 29, then resume each duel. On Oxide Station, check Platinum's relic finish on race 25 and Rainbow's cycling colors on race 30. Watch each pull away on the first countdown frame. Win and continue from the shop to races 26 and 31. |
| Endless skin unlocks | Win the race-25 and race-30 duels with different racers. Check the skin unlock message after each win. Restart CTR Run, choose each winner and press R2 to preview their earned color. Confirm and check the racer and kart on the grid. Repeat a duel with an Extra Life and finish second to verify that the skin stays locked for that racer. |
| Campaign finish and retry | Spend an Extra Life on a boss loss and check that Resume brings back that same boss. Beat race 20 and confirm the Campaign record. Press Cross, make a shop purchase and check it on the race-21 grid. On another clear, use Triangle and Resume Run to check that the same racer, seed, bank and upgrades appear on race 21. |
| Title and controller | Open **CTR Run → New Run**. Check that the selected racer rotates in 3D and that an unlockable racer can be selected. Cancel back to the CTR Run submenu, then reopen New Run and confirm that the chosen racer starts the first race. Open Arcade with a fresh profile to check the standard roster locks. |
| Progression | Finish first and leave the shop with **Next Race**. From race 11, watch the CPU on Sewer Speedway and check for late-run rivals and more targeted item use. |
| Wumpa Shop | Break a crate with room for three fruit, including once with Big Haul active. Finish first with eight fruit and confirm the shop adds 13 to the bank. Buy a Common upgrade, save and resume to check the purchase and remaining bank balance. |
| Wumpa Wallet | Choose **Enter Seed** and enter `54`. Win Polar Pass with 10 fruit and buy Wumpa Wallet from the first shop for 10. Save and resume on Coco Park. Collect up to 15 fruit and finish first with a full wallet. The shop should show 15 finish fruit plus the 5-Wumpa win bonus. |
| Spare Shield stacks | Buy two Spare Shields from separate shops for 5 and 10 Wumpa. Take three rival item hits spaced far enough apart for hit invincibility to wear off. Check that two are blocked, the third deals damage, and both charges return at the next grid. |
| High Scores | Win at least one race, then lose to end the run. Enter and save initials on a qualifying run. Restart and open **CTR Run → High Scores** to verify the record. |
| Save and resume | Win a race, buy an upgrade in the Wumpa Shop, and press Select to save and return to the main menu. Choose Resume Run and check that the next race starts with your racer, purchase, remaining bank and win count. During a race, test Save and Quit in the pause menu to checkpoint that race. |
| Defeat and reset | Lose with an Extra Life and check that the next race is available. Lose again after spending it and verify the results and cleared run slot. |
| Starting grid and reserves | Check the player starts eighth in a full field and second in Penguin Yay One. Gain boost and check that the unlabeled reserve bar grows beside the powerslide meter. With seed 19, check the full reserve bar and active boost on the CPU field. After a win, check the next race number in the Wumpa Shop. |
| Random events | Launch each test seed and check the event name and effect. With seed 20, verify the world and minimap are reflected, the HUD is readable, and left and right steer as shown. Save and resume during an event and confirm the same event returns. |
| Reward indicators | Buy ALL IN and Spare Shield. Fire a crate item while the green bubble surrounds the kart. With an empty slot, press the same button and check that the bubble stays attached. Activate ALL IN with 10 Wumpa banked and check that the prompt dims. Spare Shield yields to the mask or an equipped item shield, then becomes visible again. Let a rival hit you with a bomb and check that the bubble pops and returns at the next grid. |
| Item Box Rain | Enter seed 109 for Sewer Speedway. Watch two successive boxes fall, drive through a landed box with an empty slot, and let the roulette finish. Collect another while holding the item. It should break and preserve your item. Pause during a fall and resume, then start the following race and check that the rain has cleared. |
| It’s Raining Wumpa | Enter seed 17 on Coco Park or 88 on Crash Cove. Drive through a landed fruit with a held item, check the fruit counter, and let a rival collect the next one. At ten fruit the counter stays full. Finish the race and check the shop payout. |
| N. BRIO STRIKES BACK | Enter seed 13 in the campaign. Check for alternating red and green beakers falling onto the racing line and a smooth red-to-green scenery pulse. Hit a red beaker with an unshielded kart to see the cloud. Check that a green hit spins out a racer, then finish and verify that the next ordinary race uses its usual colors. |
| Big Heads, Tiny Karts | Start seed 18. Check heads, wheels and chassis on the grid and while steering. On the next ordinary race, check that all racers have their usual proportions. |
| Disco Night | Enter seed 31 on Cortex Castle. Watch the road, walls and sky change with your kart through a full cycle. Pause and resume to check the timing. Compare character faces, item crates and HUD icons with an ordinary race. |
| What Are You Looking At? | Enter seed 72. Check that the chase camera sees your racer's face on the grid. Accelerate, steer, powerslide and fire a forward item. Watch the CPUs take the first turn. Check the following ordinary race for forward-facing racers. |
| No Cutting Corners | Enter seed 774, win the first race and go straight to **Next Race**. On Roo’s Tubes, take the signed dirt cut inside the final bend. Check the bank wipe notice, carried fruit and finish payout. Repeat on the regular road to keep the bank. Seed 44 starts on Sewer Speedway to test the high tunnel and lower road. |
| Oxide's Calling Card | Reach race 11 on seed 147. Check that both instruction lines fit inside the opening banner. Beat Oxide to halfway and finish first to earn the 20-Wumpa shop bonus. Let him pass halfway first and win to check the ordinary payout. A loss with an Extra Life also forfeits the bonus. |
| Crate events | On seed 958, break a golden crate twice and verify only one 5-Wumpa bonus on a win. On seed 37, watch CPUs collect converted item boxes, converted Wumpa crates and extra track Nitros. Each pickup gives the collector one item use and consumes the crate. Hit a fresh Nitro beside a CPU and check that only your kart takes the blast. Check that a kart-dropped Nitro can still hit a CPU. Finish fruit and Rival Bounty pay out with zero win bonus. On seed 141, hop off the first delivery and check for another at 16 seconds. |
| Hopping Mad! | Enter seed 141. Watch the scenery turn red at two seconds and return to normal at four. At eight seconds, check that only your kart receives TNT. Hop it off near a CPU and check that the CPU keeps racing through the blast. Let the next crate detonate on your kart. During a later delivery, hit a carried crate with a bowling bomb and check that the next wave still arrives. |
| Adventure | Load a regular Adventure slot and check its character, progress and hub behavior. Verify the Adventure save remains usable after a CTR Run. |

The asset-free unit tests cover deterministic track and reward draws, course uniqueness, rival gating, repeatable rewards, rare offer weighting, checkpoint validation and the run state machine.

