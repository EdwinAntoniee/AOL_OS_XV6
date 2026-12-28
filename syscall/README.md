# Implementasi System Call: `setpriority` & `getpriority` (`xv6-riscv`)

Bagian ini menambahkan dua *system call* baru sekaligus menyesuaikan *scheduler* bawaan `xv6-riscv` agar proses dijalankan berdasarkan tingkat prioritas.

## Konvensi Prioritas
- Rentang nilai: **`1` sampai `10`**
- **`1`** = prioritas paling tinggi
- **`10`** = prioritas paling rendah
- **`5`** = nilai default untuk setiap proses baru

## Apa Saja yang Diubah?
1. **Menambah atribut prioritas pada proses (`kernel/proc.h`, `kernel/proc.c`):** Setiap proses (`struct proc`) kini menyimpan nilai `priority`, dengan nilai awal `5` saat proses dibuat.
2. **Menambahkan 2 *system call* baru (`kernel/syscall.h`, `kernel/syscall.c`, `kernel/sysproc.c`, `kernel/defs.h`):**
   - `setpriority(pid, priority)` – mengubah prioritas proses dengan `PID` tertentu (validasi nilai `1–10`; mengembalikan `0` jika berhasil atau `-1` jika gagal).
   - `getpriority(pid)` – membaca nilai prioritas suatu proses berdasarkan `PID` (mengembalikan `-1` jika tidak ditemukan).
3. **Menghubungkan ke program user (`user/user.h`, `user/usys.pl`):** Agar program C biasa bisa memanggil `setpriority()` dan `getpriority()` ke kernel.
4. **Mengubah *scheduler* (`kernel/proc.c`):** Dari *Round-Robin* biasa menjadi *Priority Scheduling*—*scheduler* memilih proses berstatus `RUNNABLE` dengan angka prioritas paling kecil untuk dijalankan lebih dulu.
5. **Program penguji (`user/testprio.c` & `Makefile`):** Membuat 3 proses *child* (`LOW = 9`, `MED = 5`, `HIGH = 1`) dengan beban kerja yang sama untuk membuktikan urutan selesainya mengikuti prioritas.

## Cara Compile & Menjalankan Demo
Di dalam folder `xv6-riscv` (setelah menerapkan `syscall_changes.patch` dan menyalin `testprio.c` ke `user/`):

```bash
make clean
make CPUS=1 qemu
```

Begitu `xv6` selesai boot dan menampilkan prompt `$`, jalankan:

```text
$ testprio
```

### Hasil yang Diharapkan
Meskipun `LOW` (PID 5) dibuat paling awal dan `HIGH` (PID 7) dibuat paling terakhir, urutan penyelesaiannya tetap mengikuti prioritas (`HIGH` → `MED` → `LOW`):

```text
$ testprio
=== Demo Priority Scheduling (1=Highest, 10=Lowest) ===
[PARENT] Set PID=5 (LOW ) -> Priority=9 (read: 9)
[PARENT] Set PID=6 (MED ) -> Priority=5 (read: 5)
[PARENT] Set PID=7 (HIGH) -> Priority=1 (read: 1)
[START]  Child HIGH | PID=7 | Priority=1
[FINISH] Child HIGH | PID=7 | Priority=1
[START]  Child MED  | PID=6 | Priority=5
[FINISH] Child MED  | PID=6 | Priority=5
[START]  Child LOW  | PID=5 | Priority=9
[FINISH] Child LOW  | PID=5 | Priority=9
=== All Process Executed! ===
```
