/* Simulasi time-sharing: Round-Robin dengan signals dan timers (Linux) */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define NPROC   3
#define QUANTUM 1000   /* jatah CPU per giliran (ms) */

typedef struct {
    pid_t pid;
    int burst;      /* total waktu yang dibutuhkan (ms) */
    int remaining;  /* sisa waktu (ms) */
    int finish;     /* waktu selesai (ms) */
} Process;

static volatile sig_atomic_t timer_expired = 0;
static volatile sig_atomic_t interrupted = 0;

static void on_alarm(int sig)     { (void)sig; timer_expired = 1; }
static void on_interrupt(int sig) { (void)sig; interrupted = 1; }

/* Kerjaan child: sibuk terus, lapor tiap 250 ms waktu CPU */
static void run_child(int id)
{
    struct timespec t;
    long last = 0;

    signal(SIGINT, SIG_IGN);      /* Ctrl+C diurus parent */
    raise(SIGSTOP);               /* tunggu dijadwalkan */

    for (;;) {
        clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
        long used = t.tv_sec * 1000 + t.tv_nsec / 1000000;
        if (used - last >= 250) {
            last = used;
            printf("      P%d bekerja... (CPU time %ld ms)\n", id, used);
        }
    }
}

static void set_handler(int sig, void (*handler)(int))
{
    struct sigaction sa = {0};
    sa.sa_handler = handler;
    sigemptyset(&sa.sa_mask);
    if (sigaction(sig, &sa, NULL) == -1) {
        perror("sigaction");
        exit(EXIT_FAILURE);
    }
}

static void start_timer(int ms)
{
    struct itimerval it = {0};    /* it_interval 0 = sekali bunyi */
    it.it_value.tv_sec = ms / 1000;
    it.it_value.tv_usec = (ms % 1000) * 1000;
    if (setitimer(ITIMER_REAL, &it, NULL) == -1) {
        perror("setitimer");
        exit(EXIT_FAILURE);
    }
}

static void kill_all(Process p[], int n)
{
    for (int i = 0; i < n; i++) {
        if (p[i].remaining > 0) {
            kill(p[i].pid, SIGKILL);
            waitpid(p[i].pid, NULL, 0);
        }
    }
}

int main(void)
{
    Process p[NPROC] = { {0, 3000, 3000, 0},
                         {0, 5000, 5000, 0},
                         {0, 2000, 2000, 0} };
    sigset_t block, old;
    int clock_ms = 0, done = 0, status;

    setvbuf(stdout, NULL, _IOLBF, 0);

    set_handler(SIGALRM, on_alarm);
    set_handler(SIGINT, on_interrupt);
    set_handler(SIGTERM, on_interrupt);

    for (int i = 0; i < NPROC; i++) {
        pid_t pid = fork();
        if (pid == -1) {
            perror("fork");
            kill_all(p, i);
            return EXIT_FAILURE;
        }
        if (pid == 0)
            run_child(i + 1);
        p[i].pid = pid;
        waitpid(pid, &status, WUNTRACED);   /* pastikan sudah stop */
        printf("P%d dibuat (PID %d, burst %d ms)\n", i + 1, (int)pid, p[i].burst);
    }

    /* Blok sinyal supaya tidak lolos sebelum sigsuspend() */
    sigemptyset(&block);
    sigaddset(&block, SIGALRM);
    sigaddset(&block, SIGINT);
    sigaddset(&block, SIGTERM);
    sigprocmask(SIG_BLOCK, &block, &old);

    printf("\n=== Round-Robin, quantum %d ms ===\n", QUANTUM);

    for (int i = 0; done < NPROC && !interrupted; i = (i + 1) % NPROC) {
        if (p[i].remaining == 0)
            continue;

        int slice = p[i].remaining < QUANTUM ? p[i].remaining : QUANTUM;
        printf("[t=%5d ms] P%d JALAN   (sisa %d ms)\n",
               clock_ms, i + 1, p[i].remaining);

        timer_expired = 0;
        start_timer(slice);
        kill(p[i].pid, SIGCONT);            /* dispatch */

        while (!timer_expired && !interrupted)
            sigsuspend(&old);               /* tidur sampai ada sinyal */

        kill(p[i].pid, SIGSTOP);            /* preempt */
        waitpid(p[i].pid, &status, WUNTRACED);
        if (interrupted)
            break;

        clock_ms += slice;
        p[i].remaining -= slice;

        if (p[i].remaining == 0) {
            kill(p[i].pid, SIGKILL);
            waitpid(p[i].pid, &status, 0);
            p[i].finish = clock_ms;
            done++;
            printf("[t=%5d ms] P%d SELESAI\n\n", clock_ms, i + 1);
        } else {
            printf("[t=%5d ms] P%d DIHENTIKAN (sisa %d ms)\n\n",
                   clock_ms, i + 1, p[i].remaining);
        }
    }

    if (interrupted) {
        start_timer(0);
        kill_all(p, NPROC);
        printf("\nDihentikan user, semua child dibersihkan.\n");
        return EXIT_FAILURE;
    }

    double total_tat = 0, total_wait = 0;
    printf("Proses  Burst  Selesai  Turnaround  Waiting  (ms)\n");
    for (int i = 0; i < NPROC; i++) {
        int tat = p[i].finish;              /* semua datang di t=0 */
        int wait = tat - p[i].burst;
        total_tat += tat;
        total_wait += wait;
        printf("P%-6d %5d  %7d  %10d  %7d\n",
               i + 1, p[i].burst, p[i].finish, tat, wait);
    }
    printf("Rata-rata turnaround: %.2f ms\n", total_tat / NPROC);
    printf("Rata-rata waiting   : %.2f ms\n", total_wait / NPROC);
    return EXIT_SUCCESS;
}
