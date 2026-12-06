# The Programmer's Nightmare — Kamus Hash (Strukdat B1)

Aplikasi desktop **Kamus Dwibahasa Indonesia ⇄ Inggris** bertema **The Programmer's Nightmare** yang dibangun menggunakan **C++17**, **SDL2**, dan **Dear ImGui**. Struktur data utama adalah **Hashmap** yang diimplementasikan from scratch mengikuti materi **`9 Hashmap.pdf`**: `Hashmap` memiliki `root: Node`, dan setiap `Node` menyimpan `key`, `value`, `left`, `right`, `parent`, serta `red`.

> Catatan: materi Hashmap memakai Node bergaya Red-Black Tree (bukan `std::unordered_map`). Karena itu operasi `add`, `remove`, `rotateToLeft`, dan `rotateToRight` mengikuti algoritma pada materi tersebut. File `8 Red-Black Tree.pdf` hanya menjadi referensi algoritma penyeimbang.

---

## Fitur Utama

1. **Halaman Depan (Splash Screen)**
   - Judul **The Programmer's Nightmare** dan daftar 5 anggota kelompok dengan palet **merah, hitam, dan putih**:
     1. Ghithrif Asyraf (`11251008`)
     2. Abdul Mutalif (`11251038`)
     3. Kenzo Faeyza Xavier (`11251058`)
     4. Dzaky Icksan Kastara (`11251070`)
     5. Edwin Kurniawan Eka Julianda (`11251082`)
   - Masuk ke kamus dengan tombol **Masuk ke Kamus**, atau menekan **`ENTER`** / **`SPASI`**. `Esc` untuk keluar aplikasi.
   - Tombol **Background** di pojok kanan atas untuk mengganti latar. Ukuran teks menyesuaikan ukuran jendela.

2. **Kamus Dwibahasa Berbasis Hashmap**
   - Mendukung pencarian dua arah: **Indonesia → Inggris (`ID -> EN`)** dan **Inggris → Indonesia (`EN -> ID`)**.
   - **Deteksi bahasa otomatis** dari kata yang diketik (cocok persis, lalu awalan kata).
   - Dua `Hashmap` terpisah dipakai untuk ID→EN dan EN→ID.
   - Class `Hashmap` (`include/HashMap.hpp`) menyediakan operasi `add`, `remove`, `rotateToLeft`, `rotateToRight`, pencarian, validasi 5 properti Red-Black, serta snapshot visualizer.
   - Dilengkapi **Autocomplete**, **History** pencarian, dan contoh istilah cepat.

3. **Visualizer Struktur Data**
   - Tab **Visualisasi Hash** tetap menampilkan distribusi bucket, isi rantai, load factor, jumlah bucket terisi, dan rantai terpanjang persis seperti tampilan sebelumnya.
   - Snapshot bucket dihitung dari seluruh key Hashmap memakai djb2 khusus untuk kebutuhan visualisasi, sehingga tampilan GUI tidak berubah meskipun struktur penyimpanan sekarang adalah Red-Black Tree.
   - Hasil pencarian ditandai dengan *highlight* emas.

4. **Tema & Custom Background**
   - Tema **Obsidian Black & Crimson Red** (`ThemeHelper::applyRedBlackTheme()`).
   - Background bawaan (`assets/bg.jpg`), mode polos, dan gambar kustom (`.png`, `.jpg`, `.jpeg`, `.bmp`) dari `assets/backgrounds/`.

5. **Gimmick Interaktif & Mini-Game Rahasia**
   - **Gimmick layar penuh** (`include/SearchGimmick.hpp`): `bug`, `cookie`, `firewall`, `phishing`, `spam`.
   - **Mini-game Debug Invaders** (`include/DebugInvaders.hpp`): dipicu dengan `debug invaders`, `invaders`, `shooter`, atau `game`.
   - **Antarmuka `EasterEgg`** (`include/EasterEgg.hpp`) sebagai kelas dasar abstrak polimorfik.

---

## Struktur Proyek

```text
Strukdat-kel-1/
├── assets/
│   ├── bg.jpg
│   └── backgrounds/
├── data/
│   └── dictionary.csv
├── include/
│   ├── AppUI.hpp               # UI utama + splash + background picker
│   ├── DebugInvaders.hpp       # Mini-game rahasia Debug Invaders
│   ├── DictionaryData.hpp      # Loader & parser data/dictionary.csv
│   ├── DictionaryEngine.hpp    # Antarmuka backend kamus
│   ├── DictionaryTypes.hpp     # Tipe bersama: Direction, LookupResult, NodeView, HashBucketView
│   ├── HashMap.hpp             # Hashmap: Node + add/remove/rotasi + snapshot visualizer
│   ├── HashDictionary.hpp      # Kamus dua arah berbasis dua Hashmap
│   ├── SearchGimmick.hpp       # Manajer gimmick layar penuh
│   ├── ThemeHelper.hpp         # Preset tema warna
│   ├── TextUtil.hpp            # Normalisasi & trim string
│   ├── EasterEgg.hpp           # Antarmuka dasar polimorfik
│   └── EggDrawUtil.hpp         # Helper menggambar teks visualizer
├── src/
│   ├── main.cpp                # Entry point SDL2 + Dear ImGui + setup font
│   ├── AppUI.cpp               # Halaman depan, deteksi bahasa, panel pencarian & hasil
│   ├── DictionaryData.cpp
│   ├── HashDictionary.cpp      # Backend Hashmap
│   └── TextUtil.cpp
├── tests/
│   └── test_hashmap.cpp        # Unit test Hashmap, rotasi, remove, HashDictionary
├── libs/
│   ├── imgui/
│   └── stb_image.h
├── Makefile
└── CMakeLists.txt
```

---

## Cara Build & Menjalankan

### Prasyarat
- Compiler C++17 (`g++` atau `clang++`)
- Library **SDL2**

### Menggunakan `make`
```bash
# Build aplikasi Kamus Hash
make

# Build dan langsung jalankan
make run

# Unit test
make test

# Bersihkan file hasil build
make clean
```

### Menggunakan `CMake`
```bash
cmake -S . -B build
cmake --build build
./build/kamus_app

# Unit test
ctest --test-dir build --output-on-failure
```

### Troubleshooting Windows / MSYS2

Jika muncul error `0xc0000139` (`STATUS_ENTRYPOINT_NOT_FOUND`):

- Penyebab umum: Windows memuat `SDL2.dll` lama dari `C:\Windows\System32`.
- Solusi: build lewat CMake. `CMakeLists.txt` otomatis menyalin `SDL2.dll`, `libstdc++-6.dll`, `libgcc_s_seh-1.dll`, dan `libwinpthread-1.dll` yang benar ke folder `build/`.
- Gunakan terminal **MSYS2 UCRT64**, bukan MinGW lama.

---

## Detail Implementasi Hashmap

- **Class utama**: `Hashmap` dengan `root: Node`.
- **Node**: `key`, `value`, `left`, `right`, `parent`, `red` (sesuai UML `9 Hashmap.pdf`).
- **Operasi**: `add`, `remove`, `rotateToLeft`, `rotateToRight`.
- **Penyeimbangan**: BST insert/delete dilanjutkan fix-up Red-Black (recoloring + rotasi).
- **Kompleksitas**: add/search/remove `O(log n)`.
- **Normalisasi kunci**: `TextUtil::normalizeKey()` agar pencarian case-insensitive dan toleran spasi berlebih.
- **Tanpa STL map**: tidak memakai `std::unordered_map` maupun `std::map`.
- **Visualizer**: snapshot bucket (djb2) dipertahankan agar tampilan tab **Visualisasi Hash** tetap sama seperti sebelumnya.

---

## Format Dataset (`data/dictionary.csv`)

Setiap baris non-komentar menggunakan pemisah `|` dengan format:
```text
id|indonesia|english|kategori|deskripsi
```
Baris yang diawali `#` dan baris kosong diabaikan.
