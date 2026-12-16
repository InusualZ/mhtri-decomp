---
id: 354
title: Check element destructors when placement array new passes zero
status: works
problem: Each placement array allocation is one instruction short and lacks the destructor address relocations.
tags: [source-shape, symbols, relocations]
applies: [Wii/1.3]
demo:
---

# 354. Check element destructors when placement array new passes zero

The `NwResMemoryManager` constructor was 12 bytes short. At three
`__construct_new_array` calls, MWCC passed a null destructor with
one `li`. Retail used a `lis` and an `addi` to load each destructor
address. The constructor pointers already agreed.

Trace each address back to the element owner. For `Emitter`,
`ParticleManager` and `Particle`, each target is a 68-byte function
that checks the object and deletion flag before calling operator delete.
An empty nonvirtual destructor generated those instructions, including
the call relocation. The compiler supplies the deletion check.

Declare the destructor where the allocation sees the element type.
Replace the owner's stand-in with the actual destructor and use the
compiler's mangled name in the symbol map. Check both halves of each
address load and verify that the owner still emits the same code.

The constructor grew from 1,372 to 1,384 bytes. All 65 relocations
matched. The three owner functions stayed exact and the rebuilt DOL
passed the pinned hash.
