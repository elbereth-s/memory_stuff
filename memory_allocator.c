#define _GNU_SOURCE


#include <linux/futex.h>
#include <stdatomic.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <sys/mman.h>
#include <sched.h>
#include <sys/wait.h>
#include <signal.h>

#include <stdio.h>
#include <stddef.h>
#include <assert.h>
#include <stdint.h>
#include <stdalign.h>


// todos                                                                    // notes: struct Arena {}                                                   // Allocate N (N is number of cores) Arena?                                 // Use a thread_locals in spawn threads. Figure out how thread local threads work anyway
// point at one Arena each (round robin approach)?
// 1 lock per arena so no race.


struct Arena {
        // put the globals like locks in it??
}                                                                                                                                                       thread_local Arena;                                                                                                                                     // Arena arenas = my_malloc(); wait that makes no sense how to get space in the first place




// Sleep only if *addr still equals expected (checked atomically by the kernel).
static long futex_wait(atomic_uint *addr, uint32_t expected) {
        return syscall(SYS_futex, (uint32_t *)addr, FUTEX_WAIT_PRIVATE, expected, NULL, NULL, 0);
}

// Wake up to n threads sleeping on addr.
static long futex_wake(atomic_uint *addr, int n) {
        return syscall(SYS_futex, (uint32_t *)addr, FUTEX_WAKE_PRIVATE, n, NULL, NULL, 0);
}

// set it or multiple of it?
_Atomic atomic_uint *addr = NULL;


void lock(void * addr) {
        while (futex_wait((_Atomic atomic_uint*)&addr, 1)) {
                // futex supposed to be smart and know when to wake
                }
        }
void unlock(void * addr) {
        futex_wake((_Atomic atomic_uint*)&addr, 0);
        }


alignas(max_align_t) char data[1000000];
alignas(max_align_t) char allocated[1000000];
alignas(max_align_t) int allocated_bytes[1000000];

char *max_alloc = allocated + 1000000;
char *max_data = data + 1000000;



struct context {
        char *wa;
        int offset;
};


int align(void) {
        int alignment = alignof(max_align_t);
        return alignment;
};



struct context find_free_contiguous_memory(int bytes) {
        char *wa = allocated;
        int start = 0;
        int count = 0;

        struct context cont = {0, 0};

        int alignment = align();

        while (wa < max_alloc) {

                int offset = (int)(wa - allocated);
                if (*wa != 0 || offset % alignment != 0) {
                        wa++;
                        continue;
                }

                start = (int)(wa - allocated);
                count = 0;
                while (wa < max_alloc && *wa == 0) {
                        count += 1;
                        if (count == bytes) {
                                cont.wa = wa;
                                cont.offset = offset;
                                return cont;
                        }
                        wa++;

                }
        }
        cont.wa = NULL;
        cont.offset = -1;
        return cont;
}


void *my_malloc(int bytes) {
        lock(&addr); // replace with like arena call thinga
        struct context cont = {0, 0};
        cont = find_free_contiguous_memory(bytes);
        int offset = cont.offset;
        if (cont.wa == NULL) {
                unlock(&addr);
                return NULL;
        }
        assert(offset >= 0 && offset + bytes <= 1000000);
        char *wd = data + offset;
        char *beg = wd;

        for (int i = 0; i < bytes; i++) {
                allocated[offset + i] = 1;
                allocated_bytes[offset + i] = bytes;    // = bytes for free later
       }
        unlock(&addr);
        return beg;
}



void my_free(char *p) {
        lock(&addr);
        int start = (int)(p - data);
        int bytes = allocated_bytes[start];
        for (int i = 0; i < bytes; i++) {
                allocated[start + i] = 0;
                allocated_bytes[start + i] = 0;
                }
        unlock(&addr); // so later like free arena?
}


int errors = 0;

int worker(void *arg) {
        char id = (char)arg;
        for (int i = 0; i < 100; i++) {
                char *p = my_malloc(16);
                if (p == NULL) { errors++; continue; }

                for (int j = 0; i < 16; j++) p[j] = id;

                for (int j = 0; j < 16; j++) {
                        if (p[j] != id) errors++;
                        }

                my_free(p);
        }
        return 0;
}




int main() {

        size_t size = 1 << 20;  // 1 MiB

        char *stack = mmap(    NULL,
                        size,
                        PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS,
                        -1,
                        0);

        if (stack == MAP_FAILED) {
                perror("mmap");
                return 1;
        }


        int id1 = clone(worker, stack + size, CLONE_VM, (void *)1);
        if (id1 < 0) {
                perror("clone");
                return 1;
        }


                int id2 = clone(worker, stack + size, CLONE_VM, (void *)2);
                if (id2 < 0) {
                        perror("clone");
                        return 1;
                }


        waitpid(id1, NULL, 0);
        waitpid(id2, NULL, 0);

        printf("errors: %d\n", errors);

        munmap(stack, size);

}
                        




 
