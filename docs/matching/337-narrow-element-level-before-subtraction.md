---
id: 337
title: Narrow an element level before subtracting resistance
status: works
problem: A signed absolute-value comparison emits two extra extsh instructions after selecting a byte or a default level.
tags: [source-shape]
applies: [Wii/1.0]
demo:
related: [200, 335]
---

# 337. Narrow an element level before subtracting resistance

**Problem.** In `hit_damage_pl`, the candidate computed the selected element level and the
resistance subtraction in a 32-bit temporary. The later absolute-value test narrowed it on
both sides of a conditional. The resulting function was eight bytes larger than retail.

**Why it happens.** The stored quantity is signed 16-bit. Choosing the input value, applying
resistance and comparing the result are separate operations. Their types determine where
Wii/1.0 emits the sign extension. Changing only the local's declaration did not reproduce
the instruction sequence.

**How to work it.** Give both input arms the narrow type, subtract resistance from the
selected local, then use the resulting value directly throughout the comparison. Compare
the complete function because narrowing can also change register assignment elsewhere.

**Result.** This restored the retail size of 2,000 bytes. Separate damage and resistance
scales reproduced the defence calculation. Naming the two guard-angle inputs under scoped
`opt_propagation off` put the hit angle in r0 and the facing angle in r3. All instruction
bytes and 51 relocations then matched, and all 61 sibling functions retained their code.

**Example.**

```cpp
s16 level = hit->field_0x05A != 0 ? (s16)hit->field_0x05A : (s16)10;
level -= resist;
```
