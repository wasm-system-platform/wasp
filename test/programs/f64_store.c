/* Exercise f64.store using only integer-visible memory reads afterwards.
 * The seed is converted from an integer so the test does not depend on
 * floating-point loads, comparisons, or arithmetic. */

volatile double f64_store_slot;
volatile unsigned int f64_store_seed = 0x12345678u;
volatile unsigned int f64_store_high;

int main(void) {
    f64_store_slot = (double)f64_store_seed;
    f64_store_high =
        *(volatile unsigned int*)((char*)&f64_store_slot + sizeof(double) / 2);
    return (int)(f64_store_high & 0xff);
}
