In C++23, `std::format` uses `{:specifier}` syntax, similar to Python's format strings.

```cpp
str = std::format(
    "EventInfo{{ .kind={}, .is_ctrl={}, .character: O{:o}, 0x{:x} dec:{:d} }}",
    kind_name(), is_ctrl, character, character, character);
```

### Integer format specifiers

Using `character = 65` as an example:

| Specifier | Output | Description |
|---|---|---|
| `{}` | `65` | Default |
| `{:d}` | `65` | Decimal |
| `{:o}` | `101` | Octal |
| `{:x}` | `41` | Lowercase hexadecimal |
| `{:X}` | `41` | Uppercase hexadecimal |
| `{:b}` | `1000001` | Binary |
| `{:c}` | `A` | Character |
| `{:#o}` | `0101` | Octal with prefix |
| `{:#x}` | `0x41` | Hex with prefix |
| `{:#X}` | `0X41` | Uppercase hex with prefix |
| `{:04x}` | `0041` | Zero-padded hex |
| `{:#06x}` | `0x0041` | Zero-padded hex with prefix |

### Reusing the same argument

You can also use positional argument indices to avoid passing `character` three times. **This is what I'd recommend for your code.**

```cpp
str = std::format(
    "EventInfo{{ .kind={0}, .is_ctrl={1}, .character: {2:#o}, {2:#x} dec:{2:d} }}",
    kind_name(), is_ctrl, character);
```

Example output:

```text
EventInfo{ .kind=CHARACTER, .is_ctrl=false, .character: 0101, 0x41 dec:65 }
```

A few things to remember:

- Argument indices are zero-based.
- You cannot mix automatic `{}` and explicit `{0}` argument indexing in the same format string.
- `#` automatically supplies the conventional numeric base prefix.
- `{{` and `}}` produce literal braces, as you're already doing.

Your `character` member is a `wint_t`, so the integer format specifiers work directly without casting.
