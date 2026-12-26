/* Demo for idea 439: A const table with run-time initialised words hoists its loop-invariant loads
 * FLAGS: -O4,p -inline auto
 * MWCC: Wii/1.3
 * EXPECT: contains lis
 */

extern const char* gName;
extern const char* gOther;
void use(const char* name);

struct Def {
    const char* name;
    unsigned int count;
};

extern const Def defs[2] = {{gName, 3}, {gOther, 4}};

void demo_const_table(void)
{
    for (unsigned short i = 0; i < 2; i++) {
        const Def& def = defs[i];
        for (unsigned short j = 0; j < def.count; j++) {
            use(def.name);
        }
    }
}
