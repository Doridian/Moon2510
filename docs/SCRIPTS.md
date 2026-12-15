# Scripts: the VM's native functions

Campaigns, missions and AI players are compiled scripts (`.eco`, in
`Scripts.wd`). This is what is known so far about how the executable
exposes its functions to them. `make script-bindings`
(`tools/script_bindings.py`) regenerates every number here from the
Ghidra project, into `build/map/script_bindings.tsv`.

## Registration

One routine, `ScriptNatives_RegisterAll` (`006d1f60`), registers every
native: **1240 registrations of 1099 distinct functions** (101 natives
are registered more than once, likely under different object types).
Each registration is

```
desc = operator new(0x3c);
ScriptNative::ScriptNative(desc, native, flag, name, return_type, arg_type..., 0);
```

- `native`: the C++ function the script calls.
- `flag`: 0 or 1, meaning not established yet.
- `name`: always the same empty string (`00759e7c`). Names aren't
  attached here, and the routine references no native's name at all
  (its only strings are about 60 event and constant names). So the scripts
  most likely bind natives by their registration order, not by name.
  That needs confirming from an `.eco` file's import table (phase 2).
- `return_type`, `arg_type...`: refcounted type objects loaded from
  globals (`00a66d0c`, `00a66d18`, ...), the list ending in 0.

`ScriptNative::ScriptNative` (`006d13b0`) is the descriptor's constructor
(vtable `0073cf5c`): it copies the name, stores the native, takes a
reference on the return type and appends each argument type. The class
name is ours, descriptive: the executable has no RTTI.

## Errors and names

When a native gets bad arguments it calls one of the 16
`ReportScriptError_*` functions (`006cdef0`-`006ce1c0`), one per argument
signature (`_V` none, `_I`/`_II`/... integers, `_S` a string, `_X` a
pointer, mixes), passing the object, **its own name**, and the arguments.
This is the evidence for natives' names:

- 700 of the 1099 natives report a name;
- 170 names are reported by exactly one native. Those 167 natives (the
  rest collide with names already taken) are named in
  `config/symbols.tsv`, each with its registration index;
- four names (`AddBriefing`, `RegisterGoal`, `SetConsoleText2`,
  `SetConsoleTextCol2`) are reported by about 126 natives each. The
  original code passes a borrowed name there, so it says nothing about
  those natives. A few names are reported by two or three natives, likely
  one method on different object types. Neither is used as evidence.

`make script-bindings PROPOSE=1` prints symbols.tsv lines for any native
whose reported name has become unique and isn't in the file yet.

## Not established yet

- The `.eco` format and the interpreter: where the VM looks a native up
  and calls it (through the descriptor's vtable, `0073cf5c`), and how a
  script names one (registration order is the leading guess).
- What `flag` means, and which type object is which script type.
- The natives that report no name (399) or a borrowed one (~500). Their
  registration index plus the `.eco` files' import names would name them
  all, once the format is read.
