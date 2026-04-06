# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

A Qt 6 video player application written in C++. Supports common video formats with automatic FFmpeg transcoding fallback for unsupported codecs.

## Build Commands

This project uses qmake with MinGW on Windows:

```bash
# Generate Makefiles
qmake VideoPlayer.pro

# Build (debug)
mingw32-make debug

# Build (release)
mingw32-make release
```

The built executable will be in `debug/VideoPlayer.exe` or `release/VideoPlayer.exe`.

## Dependencies

- Qt 6 (modules: widgets, multimedia, multimediawidgets)
- MinGW or compatible C++17 compiler
- FFmpeg (optional, for transcoding unsupported formats)

## Architecture

**Single-window application** with three main components:

- `main.cpp` - Application entry point, creates PlayerWindow
- `playerwindow.h/cpp` - Main window with video playback controls
- `transcoder.h/cpp` - FFmpeg wrapper for format conversion

**PlayerWindow** handles:
- Video playback via QMediaPlayer/QVideoWidget/QAudioOutput
- Control bar with seek slider, volume, playback rate
- Fullscreen mode with auto-hiding controls
- Automatic transcoding on FormatError

**Transcoder** runs FFmpeg as external process:
- Converts to H.264/AAC in MP4 container
- Output placed in system temp directory
- Non-blocking, signals completion via `finished(bool ok, QString outputPath, QString message)`

## Key Implementation Details

- Control bar auto-hides after 2s during fullscreen playback
- Mouse near bottom edge (90px zone) reveals controls
- Double-click or F11 toggles fullscreen
- Escape exits fullscreen
- On format error, automatically attempts FFmpeg transcode once per file