/* Exercise f32.store using an integer-visible read of the stored bits. */

volatile float f32_store_slot;
volatile unsigned int f32_store_seed = 0x12345678u;

int main(void) {
    f32_store_slot = (float)f32_store_seed;
    const unsigned int bits = *(volatile unsigned int*)&f32_store_slot;
    return (int)(bits & 0xff);
}
