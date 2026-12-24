/* Demo for idea 441: SDK goto shapes: a shared failure exit or a jump into another block that break and return cannot write
 * FLAGS: -O4,p -inline auto
 * MWCC: Wii/1.3
 * EXPECT: count b 1 in goto_exit       the goto shape: one branch from the loop to the shared epilogue
 * EXPECT: size goto_exit 0x70       the result stays in r31 across the call and reaches one epilogue
 */
extern "C" {

void report(int);

int goto_exit(const unsigned short* p, int n)
{
    int result = -4;
    int i;

    if (p != 0) {
        for (i = 0; i < n; i++) {
            if (p[i] > 100) {
                report(i);
                goto out;
            }
        }
        result = 0;
    }
out:
    return result;
}

}
