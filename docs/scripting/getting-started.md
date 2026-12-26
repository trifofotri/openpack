# Getting started

Scripts are written in Lua. A script has three parts: `metadata`, `shared` *(optional)*, `start()` and `finish()` *(optional)*.

## Example

```lua
metadata = {
    name = "Walk",
    description = "Holds W for 2 seconds",
    author = "3443"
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

function finish()
    print("bounded keys unheld!")
end

```

### Example output

```
hello before sleep
holding key
shared variable value: 0.28
bounded keys unheld!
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
| `types.bool`   | A boolean      |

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

## The finish function

```lua
function finish()
    print("keys unheld")
end
```
`finish()` gets executed after all of the bound keys for the script get released. 

Release every key you hold inside your script. OP doesn't check for unreleased keys because it would cost performance.

## Next steps

See the [API reference](api.md) for all available functions.