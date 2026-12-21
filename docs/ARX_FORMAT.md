# Format tema `.arx` untuk arxplug-X

`.arx` adalah file **JSON biasa** (boleh dibuka di Notepad). Plugin membacanya saat dijalankan,
jadi **tema baru tidak perlu build ulang plugin**. Semua field opsional; yang tidak ditulis memakai default.

Letak tema: `Dokumen/Arsii/arxplug-X/themes/` (tombol **Folder tema** di plugin membukanya).
Plugin memantau file tema yang sedang dipakai: **simpan file -> tampilan berubah langsung** (hot reload).
Bisa juga drag & drop file `.arx` ke atas player, atau tombol **Muat .arx...**.

Warna ditulis gaya CSS: `"#RRGGBB"` atau `"#RRGGBBAA"` (AA = transparansi, `FF` = pekat).

## Skema lengkap (nilai di bawah = default untuk layout `wide`)

```json
{
  "arx": 1,
  "name": "Nama Tema",
  "author": "Arsii & Claude",

  "layout": "wide",                      // "wide" | "tall" | "pill"
  "size": { "w": 440, "h": 210 },        // ukuran kartu (px logis), opsional
  "corner": 34,                          // radius sudut kartu

  "font": { "family": "SF Pro Display", "fallback": "Segoe UI",
            "titleSize": 26, "artistSize": 21, "timeSize": 15 },

  "colors": { "text": "#FFFFFF", "textDim": "#FFFFFFC8", "accent": "#FFFFFF",
              "track": "#FFFFFF40", "icon": "#FFFFFF" },

  "glass": { "tint": "#2F6BFF", "tint2": "#1A3FD0",   // gradien kaca (kiri-atas -> kanan-bawah)
             "opacity": 0.55,                         // 0 = bening total, 1 = pekat
             "topGlow": 0.6,                          // kilau atas / spekular
             "borderOpacity": 0.6 },                  // terang garis tepi

  "shadow": { "color": "#000000", "opacity": 0.30, "radius": 18, "offsetY": 8 },

  "art":  { "show": true, "corner": 0.26, "pulse": 0.05, "path": "" },
  "viz":  { "style": "bars", "opacity": 0.22, "color": "#FFFFFF", "bars": 48 },
  "progress": { "height": 6, "knob": true },
  "icons":    { "style": "skip", "size": 26 },        // style: "skip" (|<) atau "double" (<<)
  "show": { "restart": true, "share": true, "prev": true, "next": true, "time": true },

  "meta": { "title": "auto", "artist": "auto" },      // "auto" = nama proyek DAW / nama DAW

  "control": { "mode": "host-keys",                   // "host-keys" | "media-keys" | "off"
               "play": "space", "restart": "home", "prev": "none", "next": "none" },

  "wallpaper": ["#A9CDF8", "#2F72E6", "#0A32C4"]      // hanya latar tampilan docked
}
```

### Keterangan field
- **layout**: `wide` (seperti widget musik macOS), `tall` (seperti kartu iOS besar), `pill` (kapsul kecil).
- **glass.opacity**: untuk mode transparan, 0.3-0.6 terlihat paling "kaca". Latar DAW tembus pandang
  tapi **tidak di-blur** (Windows tidak mengizinkan plugin mem-blur jendela DAW).
- **art.path**: gambar artwork (png/jpg). Path relatif dihitung dari folder file `.arx`.
- **art.pulse**: seberapa besar artwork "berdenyut" mengikuti ketukan (0 = mati).
- **viz.style**: `bars`, `wave`, atau `none` (visualizer realtime dari audio yang lewat plugin).
- **meta**: isi teks tetap, mis. `"title": "Lagu Baruku"`. `"auto"` mengambil nama proyek dari judul jendela DAW.
- **control.mode**:
  - `host-keys` kirim tombol keyboard ke jendela DAW (isi `play`, `restart`, `prev`, `next` dengan nama tombol
    yang sama dengan shortcut DAW: `space`, `home`, `end`, `enter`, `left`, `right`, `up`, `down`, `pageup`,
    `pagedown`, `f1`-`f12`, `a`-`z`, `0`-`9`, atau `none`).
  - `media-keys` kirim tombol media sistem (play/pause, next, prev) untuk aplikasi musik lain.
  - `off` tombol hanya tampilan.

## Prompt untuk AI pembuat tema
Salin ke AI, ganti bagian deskripsi:

> Kamu pembuat tema untuk plugin arxplug-X. Balas HANYA dengan satu blok JSON valid berformat .arx
> (tanpa komentar, tanpa koma di akhir) sesuai spesifikasi di bawah. Tema yang kuinginkan: <DESKRIPSI TEMA>.
> Pakai warna format "#RRGGBB"/"#RRGGBBAA". Pilih layout wide/tall/pill sesuai kebutuhan.
> <tempel isi file ARX_FORMAT.md ini>

Simpan hasilnya sebagai `namatema.arx` di folder tema.
