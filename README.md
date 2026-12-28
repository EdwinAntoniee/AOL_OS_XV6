# AOL Case Study – Operating Systems (COMP6697001)

Repositori bersama untuk pengerjaan tugas AOL Operating Systems semester 2026–2027/1. Di sini tersimpan kode perubahan *system call* di `xv6-riscv`, program simulasi *time-sharing*, *executable* Linux final, serta screenshot bukti untuk laporan.

## Anggota Kelompok
- Edwin Antonie – `2802397306`
- Michelle Pricillia Sutanto – `2802424080`
- Sabrina Arfanindia Devi – `2802448755`
- Vincent Vibhava Pranata – `2802415523`

## Struktur Folder
- `syscall/` – Perubahan *system call* (`setpriority` & `getpriority`) di `xv6-riscv` (`syscall_changes.patch`), program uji `testprio.c`, dan penjelasannya.
- `time-sharing/` – Source code program C simulasi *time-sharing* menggunakan *signals* dan *timers*.
- `executables/` – File *executable* Linux final hasil kompilasi program *time-sharing* di Ubuntu VM.
- `screenshots/` – Bukti screenshot instalasi dan pengujian (`01_ubuntu.png`, `02_gcc.png`, `03_syscall.png`, `04_timesharing.png`).

## Cara Menerapkan Patch `xv6-riscv`
Pastikan sudah berada di dalam Ubuntu VM (atau Linux) dengan `qemu-system-misc` dan `gcc-riscv64-linux-gnu` terpasang:

1. Clone repositori resmi `xv6-riscv`:
   ```bash
   git clone https://github.com/mit-pdos/xv6-riscv.git
   cd xv6-riscv
   ```
2. Terapkan patch dan salin program uji dari folder `syscall/`:
   ```bash
   git apply /path/ke/repo/syscall/syscall_changes.patch
   cp /path/ke/repo/syscall/testprio.c user/testprio.c
   ```
3. Compile dan jalankan dengan 1 CPU:
   ```bash
   make clean
   make CPUS=1 qemu
   ```
4. Setelah muncul prompt `$`, ketik `testprio` untuk melihat hasil pengujian.
