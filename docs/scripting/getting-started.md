# Getting started

Scripts are written in Lua. A script has three parts: `metadata`, `shared` *(optional)* and `start()`.

## Example

```lua
metadata = {
    name = "Air glide",
    description = "Glide through the air",
    author = "3443e"
}

shared = {
    ["sensitivity"] = types.float
}

function start()
    print("hello before sleep")
    sleep(2000)
    print("holding key")
    holdKey("W")
    sleep(2000)
    releaseKey("W")
    print("released key")
    print("shared variable value: " .. shared["sensitivity"])
end
```

### Example output

```
hello before sleep
holding key
shared variable value: 0.28
```

## Metadata


| Field | Description |
| --- | --- |
| `name` | The script's name |
| `description` | Short description |
| `author` | Who wrote it |

## Shared variables

`shared` declares the script's shared variables with openpack. Each entry is a setting name and its type.

```lua
shared = {
    ["sensitivity"] = types.float
}
```

| Type           | Meaning        |
| ---------------| -------------- |
| `types.int`    | Whole number   |
| `types.float`  | Decimal number |
| `types.string` | Text           |


## The start function

Put your macro code inside `start()`.

```lua
function start()
    holdKey("W")
    sleep(1000)
    releaseKey("W")
end
```

`start()` gets executed when the keybind set in openpack is pressed.

Release every key you hold inside your script. OP doesn't check for unreleased keys because it would cost performance.

## Next steps

See the [API reference](api.md) for all available functions.