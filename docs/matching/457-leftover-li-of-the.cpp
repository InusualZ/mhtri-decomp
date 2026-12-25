/* Demo for idea 457: A leftover li of the loop bound after a run of per-index statements: write the plain loop
 * FLAGS: -O4,p -inline auto
 * MWCC: Wii/1.3
 * EXPECT: count sth 10 in reset_timers    the loop is fully unrolled
 */
extern "C" {

struct Timers {
    short flag[5];
    short timer[5];
};

void use(int i);

void reset_timers(Timers* t)
{
    int i;

    for (i = 0; i < 5; i++) {
        t->flag[i] = 0;
        if (t->timer[i] < 0x1518) {
            t->timer[i] = 0x1518;
        }
    }
    use(i);
}

}
