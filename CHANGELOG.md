# Changelog

## 2.11 Visual Improvement (14 December 2026)

**Out of early access.** BunkerVR's first full release. Everything below is new since 2.10. To update, run the 2.11
Setup over your current installation: your saves and settings are kept.

### Added

- **Native per-eye resolution.** Each eye renders at the resolution the OpenXR runtime recommends, with square pixels,
  and is copied to the headset 1:1. Until now both eyes were cut from one window-sized picture (about 61% of a Rift's
  recommended vertical resolution). Resolution Scale (Options > Display) now scales the recommended resolution: 100% is
  what your headset asks for. Expect a higher GPU load at 100%, most on high-resolution headsets.
- **Dynamic resolution.** On GPU-bound frames the world renders at 93%, 87% or 81% of your Resolution Scale (about 15%
  fewer pixels per step) and steps back up after 1.5 s of headroom, holding longer after a step-up that had to be
  undone. CPU-bound frames never trigger it.
- **Ledge climbing.** Grip a ledge's edge with an empty hand to hang from it and pull yourself up. You climb over in a
  blink once your eyes are 25 cm above the edge, or on right stick up. A jump that falls short catches you on the edge.
  Replaces the climbing cutscene at the broken bridges.
- **Ledge grip pose.** An open-hand hold: palm against the face, fingers curled over the corner, thumb along the face.
  The palm rolls onto the top as you climb over.
- **Lockdown wheel fitted by hand.** Line it up with its shaft (within 30°) and push it on (within 7 cm), with no
  cutscene.
- **Two-handed wheels.** A second hand can grip any wheel. Rotation follows both hands, ticks and end stops are felt in
  both controllers, and either hand can let go first.
- **Wall maps by gaze.** Look at a wall map from the front, within 2.5 m, for 1.5 s to add it to your map. Gripping it
  still works.
- **Weapon collision.** The revolver and shotgun collide with walls, floors, fixed furniture and loose objects, slide
  along surfaces and hold your hand back. A gun resting on a loose object pushes it with your hand's force.
- **Weapon impacts.** The muzzle presses doors, hatches, lids and drawers like a palm. Swings knock loose objects with
  mass-scaled force, full below 2 kg and none from 10 kg, with a haptic pulse.
- **Lighter thumb strike.** Hold the trigger: your thumb plays the game's own flick-and-strike animation with the hand
  locked to the controller, and the flame catches on the down-stroke (about 0.3 s) with the game's strike sound and a
  haptic pulse. Release: the lid closes along the same arc.
- **Flame physics.** Lighter and torch flames follow a damped spring: they trail behind a swing, settle upright and
  never go out from motion. The lighter's light moves with its flame, and head turns no longer tilt them.
- **Molotov cloth.** The rag is a simulated chain draped from the bottle's neck in the game's own shape. It swings with
  the bottle, falls with gravity when tipped, stays outside the glass and carries its fire and light.
- **Epic Games Store and GOG.** Runs on the game's no-Steam executable, which both releases use, and Setup finds Epic
  Games Launcher and GOG Galaxy installs and names your launcher in its messages (#3). Not yet confirmed on a player's
  own Epic or GOG copy: reports are welcome.

### Changed

- **Grenade pins.** Pulled by your left index finger: hook the ring (grip or trigger) and pull along the pin. 2.5 cm of
  resistance with rising ticks, a release click, out at 5.5 cm (6.4 cm on the gas grenade). Pulling across the pin does
  not draw it.
- **Menus and inventory on the trigger.** Press to select; hold and move to drag items and sliders. A press survives up
  to 2° of hand rotation; held still for more than about 0.5 s it only drags. Grip no longer activates menu items.
- **Inventory book** centred in your view, with subtitles, hints and opened photos centred on it. The storage box
  likewise.
- **The game's options in VR.** Options that conflict with VR are hidden while VR runs (see the table below). Flat play
  and your saved values are untouched. In VR the game reads Aim Assist as off, Weapon Sway as on, Reduced Camera Motion
  as off and its crosshair options at their defaults; Film Grain and the game's Dynamic Resolution stay off.
- **Game hints.** The game's own Hints and Game Pausing Hints are in Options > VR > Accessibility, under Interaction
  Hints.
- **Graphics auto-detect** re-applies the headset-recommended settings after it runs.
- **Medkit audio.** The cork and drinking use the game's own medkit sounds (previously the fuel can's), however fast the
  cork is pulled.
- **Fuel tap.** Held like a door handle: your hand closes round the rod and the lever turns 1:1 with your hand around
  the tap after a 4° dead zone. It lets go on an open hand, 45 cm of separation for 0.2 s, or 0.5 s of lost tracking.

### Fixed

- Fixed bolts, buttons and switches being used, and items taken, through walls and closed doors.
- Fixed stutter while wrapping a bandage or the medkit's dressing.
- Fixed a tracking jump (seen on the Rift) lifting the view about 60 cm above the body. Jumps over 20 cm in one frame,
  faster than 8 m/s, are now absorbed.
- Fixed the view bouncing on metal gratings: the body follows the head across floor gaps up to 10 cm, never over a real
  edge.
- Fixed the game's Aim Assist turning your body and view while aiming.
- Fixed the left grip on a held grenade switching the chest flashlight instead of taking the pin.
- Fixed keys and fuses being used the flat way on a squeeze before being pushed in by hand.
- Fixed a key left half in a lock when leaving a level disabling the use button in the next.
- Fixed an empty ammo pouch handing out a bullet that wasn't there, which kept the revolver from closing.
- Fixed a grenade with its pin half drawn being stored at the chest slot or put away with X.
- Fixed the thrown gas grenade showing its pin again.
- Fixed grenades thrown by hand not counting in the game's statistics.
- Fixed the fuel tap's lever misaligning the hand, ignoring pulls and letting go too easily.

### New controls

| Action | Input |
|---|---|
| Climb a ledge | Grip the edge and pull down. Over the top 25 cm above the edge, or right stick up |
| Pull a grenade pin | Left index finger in the ring (grip or trigger), pull along the pin |
| Light the lighter | Hold the trigger. Release to close it |
| Fit the lockdown wheel | Hold it to its shaft, lined up, and push |
| Add a wall map | Look at it from the front for 1.5 s, within 2.5 m |

### The game's options in VR

| Page | Hidden while VR runs |
|---|---|
| Game | Simple Interaction Icons, Hide Crosshair; Hints and Game Pausing Hints (in Options > VR > Accessibility) |
| New Game | Vibration; Hints and Game Pausing Hints |
| Controls | Everything but Keybindings |
| Display | Dynamic Resolution, V-Sync, Framerate, Smooth Framerate, Horizontal FOV |
| Graphics | Auto Detect, Film Grain |
| Accessibility | Reduced Camera Motion, Video Distortion, input modes; Aim Assist and Weapon Sway |

## 2.10 Steady Hands (23 November 2026)

Everything below is new since 2.09. To update, run the 2.10 Setup over your current installation: your saves and
settings are kept.

### Added

- **Medkit, used by hand.** The medkit is a two-stage item: drinking from its bottle restores the first half of its
  healing, wrapping its dressing round the right forearm the second. Either half can be done on its own. See
  [Using the medkit](#using-the-medkit) below.
- **Medkit grips.** The right hand holds the bag by the middle of its bottom edge with its own finger pose (fingers
  round the back, thumb on the front, the opening facing the left hand), so the fingers never close into the bag
  however the controller is squeezed. The left hand has its own grips for the bottle and the dressing roll.
- **Medkit cues.** While Interaction Hints are set to Until Learned or Always, the part to take next pulses with the
  game's own pickup highlight, and the left controller ticks when the hand comes within reach of it.
- **Number locks (lockers).** Point at a roller and pull the trigger to turn it one step.
- **Haptics.** The revolver's shot and dry fire; the game's own rumble events (levers, landings, traps) passed to the
  controllers; a tick at the hip, shoulder and chest slots; a short tap when an action is refused.
- **Comfort for forced camera motion.** For knockdowns, the Beast's kills and deaths: a blink at the impact and at the
  landing, the edges of the view darkened while you are thrown, and darkness while the Beast covers your eyes. With
  Comfort, the game's own crouch and crawl camera moves also happen in a blink.
- **VR session recovery.** If the OpenXR session is lost mid-game (the runtime restarting, a cable coming loose), the
  game pauses and resumes by itself when VR is back.
- **Start-up without a ready headset.** The mod waits for the headset, shows a message if VR cannot start, and
  otherwise lets the game run normally on the monitor.
- **Keyboard-layout-aware input.** The controllers press the keys the game has its actions bound to, resolved through
  the active Windows keyboard layout (AZERTY, QWERTZ, Dvorak and others), and follow any key bindings you have changed.
- **Stick-jump hint.** A one-time hint at the right hand explains jumping with the right stick.
- **Lantern switch with an item held.** The lantern can be switched at the left chest while the hand holds something.

### Changed

- **Comfort is the default** for knockdowns, kills and deaths (Options > VR > Comfort > Knockdown View). No Comfort is
  unchanged, except that the view now fades out as the body hits the floor in the Beast's kills (the kills through a
  hole or on a ladder stay fully visible).
- **Standing play: the view is your real head while crouched.** In the game's crawl (hiding places, crawlspaces) the
  view stays at your real head and only the game's collision body shrinks. Leaving a crawl still crouched keeps you
  crouched. With the stick's crouch the view is lowered and your real head movement adds to it, clamped above the floor.
- **Body under the head.** The torso follows your head's height to within 2 cm, so the body no longer trails behind
  when you stand up.
- **Arm IK.** The elbow no longer snaps straight at full extension, the shoulder rises and comes forward for high or far
  reaches, and wrist roll is spread along the forearm.
- **Leg IK.** The feet ease into a walk, knee flicks are gone, and the legs straighten smoothly when you stand tall.
- **Stairs.** The view's height on stairs and steps is smoothed like a ramp, during falls, jumps and knockdowns too.
  Room-scale walking steps the body up stairs and never off an edge.
- **Body slots.** The hip, shoulder and chest slots follow your body's facing instead of your head's.
- **Right stick.** Jump and crouch need a deliberate vertical push and never fire on the spring-back of a turn. A crouch
  ends a sprint. Clicking the stick no longer takes out the flashlight: take it from your left chest.
- **Throws and put-downs** use the tracked hand velocity, independent of snap or smooth turning.
- **Held objects while turning** follow your rotation and slide along what they touch; one lost from both hands mid-turn
  drops instead of being thrown.
- **Heavy objects.** Crates and barrels pushed with open hands have the same weight as when gripped and dragged.
- **Fuel can.** Thrown fuel lands where it is aimed: at your feet on a downward shove, up to 4 m on a hard throw.
- **Dressings.** Bandages and the medkit's dressing wind on as one continuous dressing that grows under the hand.
- **At full health** bandages and medkits stay closed, with the game's own message.
- **Physics handles.** Doors, drawers, levers and wheels track the hand as closely at low frame rates as at high ones.
- **Frame-rate independence.** Arms, body and legs behave the same at 45 and 90 frames per second; the hands are drawn
  one frame sooner.
- **Accessibility toggles.** The game's toggle options (use item, sprint, interact and the rest) act as holds in VR.
- **Menu pointer.** The dot marks exactly where a press will land, with a firmer tick.
- **Rendering.** Both eyes are drawn through the same path on every runtime. This should resolve one eye looking
  brighter on some setups away from SteamVR (reported with the Meta runtime on AMD graphics and with Virtual Desktop's
  own runtime).
- **PC keys and logging.** Keyboard shortcuts work only while the game window has focus; log output is much reduced.
- **Hints** no longer mention the A button for the gun: draw it from your hip or shoulder.

### Fixed

- Fixed walking with a French (AZERTY) keyboard: pushing the stick forward or left did nothing or leaned you (issues
  #2 and #4).
- Fixed the body trailing below the view when standing up quickly or leaving a hiding place.
- Fixed the view ducking below your real head, and the game standing you up, when crouching under furniture.
- Fixed the right hand's fingers covering the medkit's opening.
- Fixed a hand caught on a door frame or a wall not coming back once the real hand was clear.
- Fixed the hands lagging behind at a sprint at low frame rates.
- Fixed the legs staying bent as if kneeling after a jump to another place or standing on stairs.
- Fixed knockdowns and re-centring behaving differently away from the middle of the play area.
- Fixed looking over your shoulder putting the shotgun away.
- Fixed A jumping as you leave the pause menu.
- Fixed the shotgun's pump and the revolver's support hand not letting go when the hand is pulled away.
- Fixed sideways flings after a snap turn, gentle put-downs being pushed away, and thrown objects passing through walls.
- Fixed carried objects swinging through closed doors.
- Fixed held objects being left behind or flung while turning.
- Fixed the trigger grabbing or using things while a gun is out but lowered, and the shotgun's next shot waiting after
  the pump has been worked.
- Fixed pausing, the headset's menu, Steam's overlay and switching windows dropping or throwing what you hold.
- Fixed a short stutter every few seconds.
- Fixed objects the mod makes for your hands (a dressing on your arm, the medkit's bag, the gas mask in your hand) being
  written into saves; any found in an older save are removed as the level loads.
- Fixed a grip you are already holding clicking a menu button as the pointer moves onto it.
- Fixed the hint labels and the bullet counter staying visible while the view fades.
- Fixed items losing their ready state during a sprint.
- Fixed smaller item issues: the hip and shoulder holsters acting when they could not, a burning flare left behind at a
  level's door, the fuel can forgetting how much it had spilt, a full bottle that could not be opened with the lantern
  out.

### Using the medkit

The medkit heals in two halves: drinking from its bottle, then wrapping its dressing round your right forearm.

1. **Take it out.** Choose the medkit in the inventory (B). It appears in your right hand, held by its bottom edge with
   the opening towards your left hand. At full health it stays shut, and the game tells you why.
2. **Open the flap.** Bring your left hand to the flap's edge by the press stud, hold Grip and lift it about 8 cm. Let
   go once it is most of the way up and it falls open; let go earlier and it falls shut again.
3. **Take the bottle.** Reach into the bag with your left hand and hold Grip. Pull the left Trigger to take out the cork.
4. **Drink.** Bring the bottle to your lips and tip it towards your face, as you would a real bottle, for about a
   second. This restores the first half. Let go of Grip and the bottle goes back into the bag.
5. **Take the dressing.** Grip the dressing roll in the bag with your left hand. The empty bag drops to the floor.
6. **Wrap your forearm.** Circle the roll around your right forearm three times, keeping your left hand close to the arm:
   away from it for more than a second, the wrapping starts again. The third turn restores the second half, and the
   dressing stays on your arm.

- Press **X** to put the medkit away at any point. Nothing is lost: put away after drinking, it keeps its dressing for
  later.
- With **Options > VR > Accessibility > Interaction Hints** set to Until Learned or Always, each step shows a hint and
  the part to take next glows.

## 2.09 Stand-To (12 November 2026)

The first public release. Stand-to was the hour before dawn when every soldier in the trench stood ready on the
fire-step. Everything below is new to anyone who hasn't been part of the private test.

**The player**
- Full arms and tracked hands with finger poses, room-scale movement, real crouching and leaning.
- Player Setup on first start: seated or standing, floor, height and body-slot positions. Recalibrate any time from
  Options > VR.
- Body slots for the revolver, ammunition, shotgun, flashlight and one chest item.
- Ladders climbed hand over hand.
- Real-body stealth: the creatures see you at your real head height, and your real pace decides how loud your steps
  are.
- Hit feedback: the edge of your view reddens on the side you were hit from, with a pulse in that hand.
- The game hears from where your head really is, so your own sounds stay put as you walk around the room.

**Items and mechanics by hand**
- Revolver, shotgun, grenades, molotovs, flares and every throwable.
- Keys, fuses, combination locks, the wrench, the bolt cutters, door and drawer handles, levers, wheels and buttons.
- Nailed planks, torn off with one hand or both.
- The fuel can, the fuel tap, the lighter, the pocket watch, the gas mask, dog tags and the bandage.
- The ending's final sequence, played by hand.

**Comfort and interface**
- Smooth or snap turning, a movement vignette, head bob options, and three ways to see knockdowns and deaths.
- Cutscenes on a cinema screen. The game's menus and messages on a panel in front of you.
- Interaction hints next to whatever your hands can reach, in the game's own lettering.
- A steady spectator view on the monitor for streaming and recording.
- The game's Gamma, Brightness and Contrast work in the headset and on the monitor.
- The game pauses when you take the headset off or open SteamVR's dashboard or the Meta menu, and Quit there closes
  it.
- A first install starts the game's graphics at lighter settings recommended for VR, once. Your own changes are
  never touched, and updates keep them.

**Installer**
- BunkerVR Setup finds the game through Steam, applies the mod to your own copy of the game's files, keeps the
  originals aside and rolls back if anything fails. Uninstalling puts the game back as it was.
- **BunkerVR Logs** on the desktop collects everything needed for a bug report into one zip.
- If a Steam update or a check of the game's files puts the game's own files back, BunkerVR says so when the game
  starts and asks you to run Setup again, instead of starting a broken VR session.

**Still in progress**
- Shotgun ammo checking.
- Fuel barrel polish and sounds.
- The heaviest areas (No Man's Land, the arena) can drop to half the headset's frame rate.
- A few scenes are still the flat game's: putting the lockdown wheel on its spindle, climbing the arena's ledge and
  the No Man's Land story scenes.
- The mod's own texts are English only. There is no left-handed mode yet.
