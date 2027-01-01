# Running on Linux

openpack needs access to your input devices. You only need to set this up once.

```bash
sudo usermod -aG input $USER
echo 'KERNEL=="uinput", GROUP="input", MODE="0660", OPTIONS+="static_node=uinput"' | sudo tee /etc/udev/rules.d/70-uinput.rules
```

Reboot, then run it as your normal user:

```bash
./build/openpack
```

## Clipboard

If you're using a clipboard copy method other than the default one `"SDL"` in the settings tab, install `wl-clipboard` (Wayland) or `xclip` (X11).