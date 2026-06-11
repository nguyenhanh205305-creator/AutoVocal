# AutoVocal — Nhut Truong Studio

Project VST3 thật bằng C++ JUCE + CMake, giao diện 1000x600 px.

## Build bằng VSCode / terminal

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

File VST3 sau build thường nằm trong:
- `build/AutoVocal_artefacts/Release/VST3/AutoVocal.vst3`
- hoặc được copy vào thư mục plugin mặc định của JUCE nếu máy hỗ trợ.

## Tính năng đã nối parameter thật

- LIVE / 20s voice sampling: nút hoạt động, LED chạy, countdown 20s, phân tích RMS và peak giọng để tự cập nhật gate/compressor/reverb/delay.
- Reverb menu: Off, Small Room, Medium Hall, Large Cathedral, Plate, Spring.
- Toggle: Reverb, Delay, Comp, EQ, De-Ess, Gate.
- Button TIEN KHECH DAI: bật/tắt preamp thật.
- DSP thật trong audio path: noise gate, auto EQ, de-esser, compressor, tempo-style delay, reverb, preamp, limiter mềm.
- VU input/output lấy level thật từ audio buffer.

Không dùng HTML trong plugin.
