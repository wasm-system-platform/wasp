/* Exercise f64.load.  The value is first written with f64.store from a runtime
 * integer conversion, then loaded back and narrowed to an integer result. */

volatile double f64_load_slot;
volatile unsigned int f64_load_seed = 0x12345678u;

int main(void) {
    f64_load_slot = (double)f64_load_seed;
    const double loaded = f64_load_slot;
    return (int)loaded & 0xff;
}
