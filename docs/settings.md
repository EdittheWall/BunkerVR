# Settings

All of BunkerVR's options are in the game's own menu, under **Options > VR**. Each one has a short explanation in
the menu itself; this page lists them all in one place.

Some things are always on: room-scale movement, jumping with the right thumbstick, finger tracking, weapon
collision, the revolver and ammunition at your hips, and three wraps of the bandage to heal. The game's own
**Gamma** setting works in the headset too.

The first time you start the game in VR after installing BunkerVR, it sets the game's graphics to lighter settings
recommended for a headset: ambient occlusion, reflections, refraction and film grain off, shadow detail medium, sun
shadows in two slices, ground tessellation off. It only ever lowers them, only that once, and only in the main menu.
Updating BunkerVR keeps your graphics as they are. You can change them in the game's own graphics options at any
time, and BunkerVR never changes them again.

Taking the headset off, or opening SteamVR's dashboard or the Meta menu, pauses the game. Choosing Quit there
closes it.

## Player

| Option | Choices | What it does |
|---|---|---|
| Play Mode | Seated, Standing | Sets your view height and moves the holster to suit |
| Height Offset | -20 cm to +20 cm | Raises or lowers your view height in the game |
| World Scale | Your calibrated size, -10% to +10% | Your size relative to the game world. Calibrating your height sets it (the middle choice); a higher percentage makes you larger, so the world looks smaller |

**Recalibrate** runs Player Setup again: play mode, floor, height, and where the holster, the ammunition pouch and
the flashlight sit on your body. To recenter your view, hold Y.

## Comfort

| Option | Choices | What it does |
|---|---|---|
| Turn Style | Smooth, Snap | Smooth turns continuously while the right thumbstick is held. Snap turns in fixed steps, which many players find more comfortable |
| Snap Turn Angle | 30, 45, 60, 90 | How far each snap turn rotates you, in degrees |
| Smooth Turn Speed | Slow to Very Fast | How fast smooth turning rotates you |
| Movement Vignette | Off, Weak, Medium, Strong | Darkens the edges of your view while the thumbsticks move or turn you. Your own movement is never darkened |
| Head Bob | Default, Off | Camera motion from walking and breathing. Default keeps a little of it |
| Knockdown View | No Comfort, Cutscene Screen, Comfort | How knockdowns, deaths and the Beast's kills are shown. Comfort (the default): through your own eyes, with a blink as you're thrown and as you land, the edges darkened while you fly, and darkness when the Beast covers your eyes or a death begins. No Comfort: through your own eyes as the game moves you, nothing softened. Cutscene Screen: on a large screen. With Comfort or Cutscene Screen, the game's crouch and crawl also happen in a blink, and the view never sways |
| Knockdown Vignette | None to Strong | How far Comfort's vignette closes in |
| Screen Effects | On, Off | Blood across your view when you're hurt, and the gas mask's view while you wear it |

Cutscenes always play on a cinema screen in a dark room.

## Movement

| Option | Choices | What it does |
|---|---|---|
| Movement Direction | Head, Left Controller | Move where you look, or where your left controller points so you can look around freely while moving |
| Movement Speed | Analog, Always Full | A small push of the thumbstick moves you slowly and a full push at full speed, or any push moves you at full speed |
| Physical Crouch | On, Off | Crouch in the game by crouching in real life. The right thumbstick always works too |
| Crouch Depth | Shallow, Normal, Deep | How far your head must lower before you crouch. Choose Shallow if crouching is difficult for you |

## Accessibility

| Option | Choices | What it does |
|---|---|---|
| Interaction Hints | Until Learned, Always, Off | The small labels that show how to use what your hands reach |
| Show Learned Hints Again | | Every hint shows again until you've used it three times |
| Game Hints | On, Off | The game's own hint messages, the same setting as in the game's Options |
| Game Pausing Hints | On, Off | Whether those hints pause the game until you press a button |
| Throw Assist | Off to High | Adds speed to thrown objects, so a gentle throw still travels far |
| Grab Reach | Short to Very Long | How far beyond your hand you can grab and use objects |
| Controller Vibration | Off to Strong | How strongly the controllers vibrate |
| Menu Pointer Smoothing | Off to Strong | Steadies the menu pointer against hand tremor |

## System

| Option | Choices | What it does |
|---|---|---|
| Menu Distance | Near, Normal, Far | How far away the game's menus and messages appear |
| Menu Size | Small, Normal, Large | How large they appear |
| Spectator Smoothing | Off to Strong | For viewers and recordings: the view on your monitor follows your head smoothly and keeps the horizon level. Off mirrors the headset |
| Spectator Field of View | Narrow, Normal, Wide | How much the spectator view shows |
| Keyboard and Mouse | On, Off | Off: only the controllers work while you play in VR, so a stray key press does nothing. Ctrl+F12 switches it at any time |

Settings are saved in `BunkerVR_settings.txt` in the game's folder.
