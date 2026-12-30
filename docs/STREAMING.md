# Playing on another screen

The game runs on your PC, and another machine shows it and sends the pad back: an Xbox 360, a phone, a tablet, a TV, a second PC.
That machine gets the full PC game, ray tracing and all, because it only has to play a video.

Start the game with `--stream`. It then:

- draws at the size and speed the other machine asked for, and hands over evenly spaced frames;
- shows the pad's buttons from the start, and draws small text a little larger;
- hides the mouse, and keeps listening to the pad when its window is not in front;
- leaves your saved settings alone. Ray tracing, detail and the rest are as you set them in the options.

| Command | What you get |
|---|---|
| `--stream` | what Sunshine was asked for; 1920x1080 at 60 if nothing says |
| `--stream 1280x720@30` | that size and speed, whatever was asked for |
| `--stream @30` | the size that was asked for, at 30 |

## Xbox 360

This needs an RGH or JTAG console. [Moonlight 360](https://github.com/everythings-gonna-be-alright/moonlight360) is somebody else's project,
made with the open-source xsdk. We have not tried it with the game yet.

1. **On the PC**, install [Sunshine](https://github.com/LizardByte/Sunshine) and open its page, `https://localhost:47990`.
2. Under **Applications**, add a new one. Name: `Fog City Fury`. Command: the full path to the game, then `--stream`:
   - Debian: `/home/you/fogcityfury/FogCityFury-Vulkan-Linux --stream`
   - Windows: `"C:\Games\FogCityFury-Vulkan-Windows.exe" --stream`
3. **On the 360**, put `moonlight360.xex` in a folder of its own and start it from Aurora.
4. Give it the PC's IP address, choose *Start streaming*, and type the PIN it shows into Sunshine's page.
5. Pick **Fog City Fury**.

Moonlight 360's own notes recommend 1080p at 60 with MPEG-2 video, which needs `mpeg2_mode = 2` in Sunshine's settings, and a network cable.
If it stutters, ask for 720p in Moonlight: the game follows.

## Anything else

Any [Moonlight](https://moonlight-stream.org) app works the same way. With **Steam Remote Play**, add the game to Steam (Games > Add a
Non-Steam Game) and put `--stream 1920x1080@60` in its launch options: Steam does not tell the game what size it wants.

## If it looks wrong

- **Black bars or a stretched picture:** the PC's screen is another shape. Sunshine can switch it while you play: put this in the
  application's *Do* command, with your own output's name (`xrandr` lists them), and your usual mode in *Undo*:
  `sh -c "xrandr --output HDMI-1 --mode ${SUNSHINE_CLIENT_WIDTH}x${SUNSHINE_CLIENT_HEIGHT} --rate ${SUNSHINE_CLIENT_FPS}"`. That is for X11.
- **Not smooth:** start it from a terminal. When it closes it prints how many frames a second it made. Below what was asked for, turn
  ray tracing or detail down.
