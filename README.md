# DI Supernova (CrownDSP)

Butuh: CMake 3.22+, Git, internet (JUCE 8.0.4 diunduh otomatis).
Windows: Visual Studio 2022 (Desktop C++). macOS: Xcode.

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

Hasil: build/DISupernova_artefacts/Release/VST3/DI Supernova.vst3
Salin ke:
- Windows: C:\Program Files\Common Files\VST3
- macOS: ~/Library/Audio/Plug-Ins/VST3

Tanpa compiler: unggah folder ini ke GitHub, buka tab Actions, unduh artifact.

Catatan: octave-up (DESTROY) diproses sebelum clipping agar terdengar jelas.
Lisensi JUCE perlu dicek sebelum plugin didistribusikan.
