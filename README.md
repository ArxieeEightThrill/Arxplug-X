# arxplug-X

Plugin VST3 **music player** bergaya macOS / iOS (liquid glass) — dibuat oleh **Arsii** dan **Claude**.

## Fitur
- UI kaca ala macOS/iOS: 3 layout (`wide`, `tall`, `pill`), artwork berdenyut mengikuti ketukan, visualizer realtime.
- Sinkron realtime dengan DAW: waktu, status play/pause, BPM, posisi birama, loop region (dari transport DAW).
- Judul otomatis dari nama proyek di jendela DAW; artis = nama DAW. Bisa diganti manual.
- **Mode transparan**: player mengambang di layar tanpa latar belakang (jendela transparan per-pixel,
  selalu di atas, tidak merebut fokus DAW).
- **Lock / Unlock / Free** untuk posisi, opsi **tembus klik** (ghost), snap ke tepi layar, Ctrl+scroll = ukuran.
- **Tema `.arx`** (JSON): muat tanpa build ulang, hot reload, drag & drop. Lihat `docs/ARX_FORMAT.md`.
- Audio tidak diubah (passthrough murni); analisis audio memakai FIFO lock-free sehingga tidak membebani audio thread.

## Cara pakai di FL Studio
1. Taruh plugin di **Master** (slot efek terakhir) supaya mendengar seluruh lagu.
2. Buka plugin -> centang **Mode transparan** -> player mengambang di layar.
3. Pilih mode **Unlock/Free** untuk memindahkan, lalu **Lock** untuk mengunci (dan opsional **Tembus klik**).

## Batasan yang jujur
- Plugin VST3 **tidak bisa** tahu "judul lagu" dari DAW; yang tersedia hanya audio + transport.
  Karena itu judul diambil dari nama proyek (judul jendela DAW) atau diisi manual.
- Panjang lagu tidak diketahui DAW -> isi manual (`m:ss`) atau pakai loop region; kalau tidak, bar menunjukkan posisi di dalam birama.
- Tombol play/prev/next mengirim **tombol keyboard** ke DAW (`control` di `.arx`); VST3 tidak punya perintah transport resmi.
- Efek blur latar tidak mungkin untuk jendela di luar plugin; kaca dibuat dengan gradien + kilau.
- Mode transparan + auto-hide memakai deteksi proses; kalau DAW dijalankan lewat bridging (proses terpisah), matikan opsi auto-hide.

## Build
Otomatis via GitHub Actions (`.github/workflows/build.yml`): push ke GitHub -> tab **Actions** -> unduh artifact
`arxplug-X-windows-vst3`. Salin folder `arxplug-X.vst3` ke `C:\Program Files\Common Files\VST3\`.

Manual (Windows, Visual Studio 2022 + CMake):
```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target arxplug_X_VST3
```
Hasil: `build/arxplug_X_artefacts/Release/VST3/arxplug-X.vst3`

Dibangun dengan JUCE 8 (lisensi AGPLv3 / komersial) — untuk pemakaian pribadi tidak masalah; kalau dibagikan, sertakan sumber.
