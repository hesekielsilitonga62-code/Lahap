<img width="1920" height="1080" alt="LO VE" src="https://github.com/user-attachments/assets/569e547d-d744-40b9-8cff-8ccf7bfad05e" />


# lahap — Aplikasi Pencarian Restoran (Qt / C++)

Versi desktop Qt Widgets dari desain web lahap: 50 restoran, peta ilustrasi
interaktif, pencarian, pengurutan, serta fitur struktur data.

> **Catatan:** Jika ingin langsung menjalankan aplikasi di Windows tanpa *build* di Qt, silakan unduh **`LahapResto-Windows.zip`** melalui menu [**Releases**](https://github.com/hesekielsilitonga62-code/Lahap/releases) di sebelah kanan, ekstrak seluruh isinya, lalu buka `LahapResto.exe`.

## Cara build

Butuh **Qt 6** (disarankan 6.5+) atau Qt 5.15, dan kompiler C++17.

### Qt Creator
1. Buka `CMakeLists.txt` (atau `LahapResto.pro` bila memakai qmake).
2. Pilih kit Qt Desktop, lalu **Build** dan **Run** target `LahapResto`.

### Terminal (CMake)
```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/ke/Qt/6.x/<kit>
cmake --build build --config Release
./build/LahapResto          # Windows: build\Release\LahapResto.exe
ctest --test-dir build      # menjalankan pengujian struktur data (ds_tests)
```

### Deploy
Setelah build Release, salin dependensi Qt dengan alat bawaan Qt:
- Windows: `windeployqt build\Release\LahapResto.exe`
- macOS: `macdeployqt build/LahapResto.app -dmg`
- Linux: `linuxdeploy` + `linuxdeploy-plugin-qt` (AppImage)

Gambar makanan dan font Plus Jakarta Sans sudah tertanam lewat
`resources/resources.qrc`, jadi tidak perlu disalin terpisah.

## Fitur dan struktur data

| Fitur | Struktur data / algoritma | File |
| --- | --- | --- |
| Urutkan Nama A–Z/Z–A, Harga termurah/termahal, Jarak terdekat/terjauh | **Quick sort** (median-of-three) | `src/ds/QuickSort.h`, `MainWindow::refresh` |
| Kotak pencarian (nama & jenis masakan, beberapa kata) | **Binary search** (lower bound) pada indeks kata kunci yang sudah di-quick sort | `src/ds/BinarySearch.h`, `src/core/SearchIndex.*` |
| Rute dari lokasi Anda, jarak per restoran, petunjuk belokan | **Graph** jalan (adjacency list) + **Dijkstra** | `src/ds/Graph.*`, `src/core/CityGraph.*` |
| Filter rentang harga + tab "Pohon Harga" | **Binary Search Tree** dengan range query | `src/ds/BinarySearchTree.h` |
| Tab "Riwayat" + tombol Kembali | **Stack** (linked list, LIFO) | `src/ds/Stack.h` |
| Tombol Pesan + tab "Antrian Pesanan" | **Queue** (linked list, FIFO) | `src/ds/Queue.h` |
| Tab "Rekomendasi" (rating tertinggi / terdekat / termurah) dan Dijkstra | **Heap / Priority Queue** (binary heap) | `src/ds/PriorityQueue.h` |

Semua struktur data ditulis sendiri (tanpa `std::sort`, `std::priority_queue`,
`std::stack`, atau `std::queue`).

## Struktur folder

```
qt/
├── CMakeLists.txt / LahapResto.pro
├── resources/            gambar makanan + font (Qt resource)
├── src/
│   ├── main.cpp
│   ├── ds/               struktur data generik
│   ├── core/             data 50 restoran, indeks pencarian, graf kota
│   └── ui/               MainWindow, MapWidget (peta), delegate kartu, tema
└── tests/test_ds.cpp     pengujian konsol untuk semua struktur data
```

## Kontrol peta
- Seret untuk menggeser, scroll untuk zoom, atau pakai tombol + / −.
- Klik pin untuk memilih restoran; **Navigasi** menampilkan rute penuh,
  **Pesan** memasukkan pesanan ke antrian.

Font Plus Jakarta Sans memakai lisensi SIL Open Font License
(`resources/fonts/OFL.txt`).
