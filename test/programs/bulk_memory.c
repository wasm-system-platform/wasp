/* Exercise bulk memory operations, including zero-length and page-boundary
 * cases.  The volatile size/zero variables keep the compiler from folding the
 * operations into plain stores and force the WebAssembly bulk-memory
 * instructions. */
#define PAGE 65536

static unsigned char source[2 * PAGE] __attribute__((aligned(PAGE))) = {
    [0] = 1,
    [PAGE - 9] = 2,
    [PAGE] = 3,
    [2 * PAGE - 1] = 4,
};
static volatile unsigned char dest[2 * PAGE] __attribute__((aligned(PAGE)));

static volatile int runtime_size = 16;
static volatile int runtime_zero = 0;

int main(void) {
    __builtin_memset((void*)(dest + PAGE - 8), 0x5A, runtime_size);
    __builtin_memset((void*)(dest + 10), 0xAB, runtime_zero);

    __builtin_memcpy((void*)(dest + PAGE - 8), (void*)(source + PAGE - 8),
                     runtime_size);
    __builtin_memcpy((void*)(dest + 100), (void*)(source + 100), runtime_zero);
    __builtin_memcpy((void*)(dest + 32), (void*)(source + 32), PAGE);

    if (dest[PAGE - 8] != source[PAGE - 8] || dest[PAGE] != source[PAGE] ||
        dest[10] != 0)
        return 1;

    int sum = 0;
    for (int i = 0; i < 2 * PAGE; i++)
        sum += dest[i];

    return sum;
}
