## Installation

**Windows** (64-bit): unzip `Lowfey-…-Windows.zip` and copy the `Lowfey.vst3` folder to `C:\Program Files\Common Files\VST3`. `Lowfey.exe` works without a DAW.

**macOS** (12 or later, Intel and Apple Silicon): unzip `Lowfey-…-macOS.zip` and copy:

- `Lowfey.vst3` to `~/Library/Audio/Plug-Ins/VST3`
- `Lowfey.component` to `~/Library/Audio/Plug-Ins/Components`

The plugin is not signed with an Apple certificate. If macOS blocks it, run this in Terminal after copying it:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Lowfey.vst3 ~/Library/Audio/Plug-Ins/Components/Lowfey.component
```

**Linux** (64-bit Intel or AMD, Ubuntu 22.04 or a system at least as new): unzip `Lowfey-…-Linux.zip` and copy the `Lowfey.vst3` folder to `~/.vst3`. `Lowfey` works without a DAW.

Then rescan the plugins in your DAW.
